"""Build two offline galleries with direct PNG links. No web dependencies."""
from pathlib import Path
from html import escape as esc
from struct import unpack
K=Path(__file__).resolve().parents[1]
P,F=K/'Pose_Studies',K/'Fordkeeper'
SHELL="""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark"><title>Pressure · @title</title>
<style>
:root{--paper:#e9e7dd;--sub:#b3bdb8;--line:#364342;--copper:#d3ad77;--mint:#9bc6b9;--ground:#101718;--serif:Georgia,serif;--mono:Consolas,monospace}
*{box-sizing:border-box}body{margin:0;background:var(--ground);color:var(--paper);font:16px/1.55 "Segoe UI",system-ui,sans-serif}main,header,footer{width:min(93%,1600px);margin:auto}
a{color:var(--mint);text-underline-offset:4px}a:hover,button:hover{color:white}button,.chip{background:none;color:var(--paper);font:inherit;padding:.51em .93em;border:1px solid #5b6d68;cursor:pointer;text-decoration:none}
button:hover,.chip:hover{background:#283c38}a:focus-visible,button:focus-visible{outline:3px solid var(--copper);outline-offset:3px}
header,footer,.actions,.bar,nav,.subhead,figcaption{display:flex;align-items:center;gap:16px;flex-wrap:wrap}
header{justify-content:space-between;border-bottom:1px solid var(--line);padding:20px 0}
.word{font:600 14px var(--mono);letter-spacing:.21em;color:var(--paper)}.word b{color:var(--copper);padding:0 9px}
nav a,footer a{font-size:.93rem;text-decoration:none}nav a:hover{text-decoration:underline}
h1,h2,h3{font:normal clamp(42px,5.25vw,81px)/1.02 var(--serif);margin:.17em 0 .31em;letter-spacing:-.035em;text-wrap:balance}
h2{font-size:clamp(30px,3.1vw,52px);margin:0}h3{font-size:clamp(23px,2vw,32px)}p{color:var(--sub);max-width:67ch;margin:.55em 0 1em}strong{font-weight:600;color:var(--paper)}
.kicker,.meta,small{font:14px/1.5 var(--mono);color:var(--copper);letter-spacing:.105em;text-transform:uppercase}.kicker{font-size:13px}
.hero{display:grid;grid-template-columns:1fr 1.36fr .91fr;gap:12px;align-items:center;padding:35px 0 18px}
.hero h1{font-size:clamp(38px,4.25vw,76px)}.hero .text{padding-right:8%}.hero img{width:100%;height:auto;max-height:71vh;object-fit:contain;display:block}.hero figure{align-self:center}
.hero .actions{margin-top:1.55em}.actions{gap:12px;font-size:.925rem}.head{padding:clamp(34px,5.5vw,76px) 0 0}
.head p{font-size:clamp(16px,1.42vw,21px);max-width:72ch}
section{margin:42px 0 54px;scroll-margin-top:24px}section .subhead{justify-content:space-between;padding:22px 0 17px;border-top:1px solid var(--line)}
.meta{color:var(--sub);font-size:12px}.row{display:grid;grid-template-columns:repeat(var(--n,3),minmax(0,1fr));gap:clamp(10px,1.15vw,20px)}
.row+.row{margin-top:24px}figure{margin:0;min-width:0}figure a{display:block;cursor:zoom-in;position:relative;overflow:hidden;background:#1b2729}
figure a:hover{outline:1px solid var(--mint)}figure img{width:100%;height:auto;display:block}
figcaption{justify-content:space-between;gap:6px;padding:10px 0 4px;font:16px/1.3 "Segoe UI",system-ui,sans-serif}
figcaption span{color:#99a9a5;font:12px var(--mono)}.textgrid{display:grid;grid-template-columns:repeat(3,1fr);gap:3vw}.textgrid p{font-size:.97rem}
footer{border-top:1px solid var(--line);padding:24px 0 40px;justify-content:space-between}footer span{font:13px var(--mono);color:var(--sub)}
dialog{border:none;max-width:none;max-height:none;width:100%;height:100%;background:#090e10f7;color:var(--paper);padding:0}
dialog::backdrop{background:#080d0e}dialog[open]{display:flex;flex-direction:column}body:has(dialog[open]){overflow:hidden}
.bar{justify-content:space-between;padding:12px 3vw;flex-shrink:0;gap:9px}#full{width:100%;height:100%;min-height:0;object-fit:contain;flex:1 1 0}
.bar .counter{color:var(--copper);font:14px var(--mono)}.bar button{min-width:43px}#capt{font:normal clamp(18px,2.4vw,28px) var(--serif)}
@media(max-width:1000px){.hero{grid-template-columns:1.27fr .9fr}.hero .text{grid-column:1/-1;padding-right:0}.hero .actions{margin:16px 0}.textgrid{grid-template-columns:1fr 1fr}nav{gap:12px}.hero h1{font-size:54px}figcaption{font-size:14px}}
@media(max-width:680px){header{padding:15px 0}.word{font-size:12px}.row,.textgrid{grid-template-columns:1fr}.row{gap:18px}.hero{gap:8px}.hero h1{font-size:43px}.hero figcaption span{display:none}.meta{font-size:11px}.kicker{font-size:12px}section{margin:34px 0}.bar{font-size:14px}.bar .actions{gap:7px}figcaption span{font-size:12px}nav a{font-size:14px}}
@media(min-width:681px){.row{grid-template-columns:var(--widths,repeat(var(--n,3),minmax(0,1fr)))}}
@media(max-width:680px){.row{grid-template-columns:1fr!important}}
</style></head><body>
<header><span class="word">PRESSURE <b>/</b> CHARACTER ART</span><nav>@nav</nav></header>
<main>@body</main><footer><span>BLENDER 5.3.1 &nbsp; / &nbsp; STAGE 01 &nbsp; / &nbsp; RIGID BLOCKOUT</span>
<nav><a href="../REVIEW.html">Original studies</a><a href="images/">PNG folder</a><a href="@blend">Blender file</a><a href="#">Top ↑</a></nav></footer>
<dialog aria-label="Full-size image viewer"><div class="bar"><span id="capt"></span><div class="actions"><a id="open" target="_blank" rel="noopener">Original PNG ↗</a><button id="close" type="button">Close</button></div></div>
<img id="full" alt=""><div class="bar"><span class="counter"></span><div class="actions"><button id="prev" type="button" aria-label="Previous image">←</button><button id="next" type="button" aria-label="Next image">→</button></div></div></dialog>
<script>
const frames=Array.from(document.querySelectorAll('figure a')), box=document.querySelector('dialog'),full=document.getElementById('full');
let current=0;
function show(n){
  current=(n+frames.length)%frames.length;
  const a=frames[current];
  full.src=a.href;
  full.alt=a.firstElementChild.alt;
  document.getElementById('open').href=a.href;
  document.getElementById('capt').textContent=a.dataset.label;
  box.querySelector('.counter').textContent=(current+1)+' / '+frames.length;
  if(!box.open)box.showModal();
}
if(box.showModal)frames.forEach((a,i)=>a.addEventListener('click',e=>{
  if(e.ctrlKey||e.metaKey||e.shiftKey||e.altKey)return;
  e.preventDefault();show(i);
}));
document.getElementById('prev').onclick=()=>show(current-1);
document.getElementById('next').onclick=()=>show(current+1);
document.getElementById('close').onclick=()=>box.close();
box.addEventListener('keydown',e=>{if(e.key==='ArrowLeft'||e.key==='ArrowRight'){e.preventDefault();show(current+(e.key==='ArrowLeft'?-1:1))}});
</script></body></html>"""
def photo(base,key,label,alt=None,context='',eager=False):
    file=base/'images'/(key+'.png')
    w,h=unpack('>II',file.read_bytes()[16:24])
    name=context+' · '+label if context else label
    alt=alt or name
    load='eager' if eager else 'lazy'
    return f'<figure><a href="images/{key}.png" data-label="{esc(name)}"><img src="images/{key}.png" alt="{esc(alt)}" width="{w}" height="{h}" loading="{load}"></a><figcaption>{esc(label)}<span>{w} × {h}</span></figcaption></figure>'
def row(*cards):
    import re
    sizes=[re.search(r'width="(\d+)" height="(\d+)"',item).groups() for item in cards]
    widths=' '.join(f'minmax(0,{int(a)/int(b):.5f}fr)'for a,b in sizes)
    return f'<div class="row" style="--widths:{widths}">' + ''.join(cards)+'</div>'
def block(id,name,caption,content):
    return f'<section id="{id}"><div class="subhead"><h2>{name}</h2><span class="meta">{caption}</span></div>{content}</section>'
def write(base,title,nav,body,blend):
    markup=SHELL.replace('@title',title).replace('@nav',nav).replace('@body',body).replace('@blend',blend)
    (base/'index.html').write_text(markup,encoding='utf-8')
    print(base.name,markup.count('<figure>'),'stills')
def poses():
    names=['A · The Bell Warden','B · The Fordkeeper','C · The Last Witness']
    labels=['Vigil','Full tilt','Crosscut','Rear watch','The oath','Flying kick']
    keys=['vigil','sprint','crosscut','watch','oath','kick']
    caps=['Kneeling with greatsword','Sprint at push-off','Two-handed swing','Reaching for the Shoto','Gauntlet to chest','Airborne strike']
    nav='<a href="../Fordkeeper/index.html">Revised Fordkeeper ↗</a><a href="overview.png">Contact sheet</a>'
    body="""<div class="head"><div class="kicker">Stage 01 &nbsp; / &nbsp; Original designs &nbsp; / &nbsp; 18 stills</div>
    <h1>Six poses, three knights</h1><p>Each row uses one camera and the same pose for all three suits. Select an image to enlarge it, then use the arrow keys to compare. The middle column shows the Fordkeeper before the new helmet and thigh plates.</p>
    <div class="actions">"""+''.join(f'<a class="chip" href="#{k}">{t}</a>'for k,t in zip(keys,labels))+'</div></div>'
    for f,(key,title,desc) in enumerate(zip(keys,labels,caps),11):
        cards=[photo(P,a+'_'+key,n,n+' · '+desc,title,f==11) for a,n in zip('ABC',names)]
        body+=block(key,title,f'Frame {f} &nbsp; / &nbsp; '+desc,row(*cards))
    body+='<p>These are posed Blender stills. The greatsword, Shoto and sheath are existing Pressure meshes. Cloth follows keyed shapes. The Last Witness’s shoulder cloth crosses the breast or neck guard in several poses. <a href="fit.json">Inspect the mesh checks</a>.</p>'
    write(P,'Six poses, three knights',nav,body,'Pressure_Knight_Poses.blend')
def fordkeeper():
    nav='<a href="#details">Details</a><a href="#action">Poses</a><a href="#change">Before &amp; after</a><a href="#motion">Movement</a><a href="#fit">Fit</a><a href="../Pose_Studies/index.html">All three knights ↗</a>'
    lead="""<div class="hero"><div class="text"><div class="kicker">Selected design &nbsp; / &nbsp; B.02</div>
    <h1>The Fordkeeper</h1><p>The last ferry fare is still pinned to her green sash. A weathered leather crown now covers the Bell Warden’s steel visor. The brim turns up on her right to clear the greatsword.</p>
    <p>The Warden’s three pointed plates replace the four narrow bands on each thigh.</p>
    <div class="actions"><a class="chip" href="Pressure_Fordkeeper.blend">Blender file</a><a href="overview.png">Review sheet ↗</a></div></div>"""
    def shot(key,label,eager=False):
        return photo(F,key,label,context='Fordkeeper',eager=eager)
    def line(*items):return row(*(shot(k,label)for k,label in items))
    body=lead+shot('portrait','The new helmet',True)+shot('three','Full figure',True)+'</div>'
    body+=block('details','Construction','Select any still to enlarge it',line(('helm','Turned brim'),('visor','Bell Warden visor'),('tassets','Three plates per thigh')))
    body+=block('action','Six new poses','Frames 11–16',line(('vigil','Vigil'),('sprint','Full tilt'),('watch','Rear watch'),('oath','The oath'))+line(('crosscut','Crosscut'),('kick','Flying kick')))
    body+=block('change','Before and after','Same scale and camera',line(('prior_front','Original Fordkeeper'),('front','Revised Fordkeeper'),('side','New profile'),('back','New rear view')))
    body+=block('motion','Movement and reach','Frames 2–8 and 10',line(('guard','Shoulder guard'),('overhead','Overhead swing'),('reach','Full grapple reach'))+
                line(('slide','Slide · original tuck'),('lift','Slide · adjusted head'))+
                line(('wall','Wall run'),('crouch','Deep crouch'),('mantle','Mantle')))
    body+=block('outline','Silhouette and range','1920 × 1080 · 120° horizontal field of view',
        '<div class="row" style="grid-template-columns:1fr 2.72fr">'+shot('silhouette','Front outline')+shot('distance','10 metres · open the original PNG to view at 1:1')+'</div>')
    body+=block('fit','Fit notes','Original 88-bone mannequin',"""<div class="textgrid">
    <div><h3>Brim and visor</h3><p>The 46.2 cm brim clears the sword in the guard, overhead, vigil and crosscut stills. Its outer edge reaches 17.5 cm from the nearest mannequin surface. The full outline needs a hitbox check in play.</p></div>
    <div><h3>Slide and mantle</h3><p>The pointed chin crosses the chest in all nine tucked slide samples. The raised head clears all nine. The thigh plates meet the waist in four of 25 mantle samples. The straps behind the knees still compress.</p></div>
    <div><h3>Wrist and cloth</h3><p>The left cuff meets the sash in guard. The wrist cover lifts out for the grapple. The existing launcher still crosses the glove and forearm at its stock mount. The reach view shows the arm without the device.</p></div>
    </div><div class="actions"><a href="README.md">Design notes and proposed budget</a><a href="fit.json">Measurements</a><a href="../Pose_Studies/index.html">Original pose studies</a></div>""")
    write(F,'The Fordkeeper',nav,body,'Pressure_Fordkeeper.blend')
if __name__=='__main__':
    import sys
    if '--fordkeeper' not in sys.argv:poses()
    if '--poses' not in sys.argv:fordkeeper()
