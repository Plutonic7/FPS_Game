"""Build a relative, offline HTML comparison and the Markdown design notes. Standard Python 3."""
import sys,json
from pathlib import Path
from html import escape as esc
sys.dont_write_bytecode=True
from review_data import *

def markdown():
    def table(rows):
        out=[]
        for i,row in enumerate(rows):
            out.append('| '+' | '.join(row)+' |')
            if i==0:out.append('| '+' | '.join(['---']*len(row))+' |')
        return '\n'.join(out)
    def pairs(items):
        return '\n'.join('- **'+label+'** — '+body for label,body in items)
    lines=['# Pressure · Knight studies',
           '**Selected design · B.03, the hooded Fordkeeper** · [Modeling plan and handoff](MODELING_PLAN.md) · [Reference artwork](Reference_Art/README.md) · [Blender file](Fordkeeper_Hood/Pressure_Fordkeeper_Hood.blend) · [Gallery](Fordkeeper_Hood/index.html)',
           '![Current Fordkeeper with the plain wool hood](Fordkeeper_Hood/overview.png)',
           'Stage 1 is complete. The next decision is approval of the proposed triangle and texture budget. The studies below document the original comparison.',
           '## Original blockouts · Blender 5.3.1',
           '[Compare matching views](REVIEW.html) · [Open the Blender file](Pressure_Knight_Stage1.blend) · [View all PNGs](renders/)',
           '![The Bell Warden, the Fordkeeper and the Last Witness on the same neutral ground](renders/lineup.png)',
           '## Recommendation · B, the Fordkeeper', RECOMMEND,
           'The selected version now wears a [plain hood](Fordkeeper_Hood/README.md) over the Bell Warden visor. The original measurements below describe the earlier designs.',
           '## Using the Blender file',TIMELINE,pairs(GUIDE)]
    for a,d in STUDIES.items():
        lines.extend(['## '+a+' · '+d['name'],d['story'],'**Read at distance** — '+d['read'],
                      '**Main risk** — '+d['risk'],'**Wear** — '+d['wear'],'### Parts and materials',
                      pairs(d['parts']),'These pieces use the shared foundation listed below.',
                      '### References and changes',pairs(d['refs'])])
    lines.extend(['## Shared construction',pairs(SHARED),CREDIT,'## Outline and distance',NOTES[0][1],table(FLAGS),
            NOTES[1][1],NOTES[2][1],'## Clipping by pose',NOTES[3][1],table(CONTACTS),'### Additional pose checks',
            NOTES[4][1],NOTES[5][1],table(MOTION),'## Equipment fit',pairs(NOTES[6:9]),'## Limits',NOTES[-1][1],
            '## Render index',table([['View']+[k+' · '+d['name'] for k,d in STUDIES.items()]]+
                [[title]+[f'[{a}](renders/{a}_{key}.png)' for a in STUDIES] for key,title,_ in VIEWS]),
            '## Evidence and rebuild',
            'The hidden body is an appended copy of [Player.blend](../Player/Player.blend). Equipment comes from the existing [AshenForge](../../Styled/AshenForge/) and [Grapple](../../Weapons/Grapple/) folders. The Blender file needs no external texture files or executable scripts to open.',
            'UE 5.9 was queried against an isolated copy of Pressure. Unreal MCP confirmed the test arena and player start. Read-only editor queries supplied the mannequin, attachment settings, equipment positions and animation landmarks. The game and its content were left untouched.',
            '- [Measured skeleton](checks/source.json) · [Selected landmarks](checks/pose_landmarks.json) · [Additional samples](checks/motion_samples.json)\n'
            '- [A contacts](checks/fit_A.json) · [B contacts](checks/fit_B.json) · [C contacts](checks/fit_C.json) · [Sampled motion](checks/motion_fit.json)\n'
            '- [Device contacts](checks/launcher.json) · [Blender and UE equipment comparison](checks/equipment.json) · [Cameras](checks/views.json) · [Saved-file verification](checks/verified.json)',
            'The scripts read the existing sibling sources and frozen landmark data. Rebuilding replaces the generated Stage 1 file, renders and reports here. Run from this directory in PowerShell with Blender 5.3.1.',
            r"""\u0060\u0060\u0060powershell
$blender = "$env:LOCALAPPDATA\Programs\blender-5.3.1-windows-x64\blender.exe"
$scene = "Pressure_Knight_Stage1.blend"
& $blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P scripts/build_stage1.py
& $blender -b --factory-startup --disable-autoexec --python-exit-code 1 $scene -P scripts/audit.py
& $blender -b --factory-startup --disable-autoexec --python-exit-code 1 $scene -P scripts/motion_checks.py
& $blender -b --factory-startup --disable-autoexec --python-exit-code 1 $scene -P scripts/audit_launcher.py
& $blender -b --factory-startup --disable-autoexec --python-exit-code 1 $scene -P scripts/render_stage1.py -- --samples 56
& $blender -b --factory-startup --disable-autoexec --python-exit-code 1 $scene -P scripts/verify_stage1.py
python -B scripts/make_review.py
\u0060\u0060\u0060""".replace('\\u0060',chr(96))])
    return '\n\n'.join(lines)+'\n'

def pairs(items):
    return '<dl>'+''.join(f'<div><dt>{esc(t)}</dt><dd>{esc(b)}</dd></div>' for t,b in items)+'</dl>'
def table(items,kind=''):
    def row(line,h):
        return '<tr>'+''.join(f'<{h}>{esc(t)}</{h}>' for t in line)+'</tr>'
    return f'<div class="scroll"><table class="{kind}"><thead>'+row(items[0],'th')+'</thead><tbody>'+''.join(row(r,'td') for r in items[1:])+'</tbody></table></div>'
def portrait(a,d):
    mark='<span class="choice">My pick</span>' if a=='B' else ''
    return f"""<article class="study {a}">
        <a class="frame" data-study="{a}" href="renders/{a}_three_quarter.png"><img alt="{esc(d['name'])} at three quarters" src="renders/{a}_three_quarter.png"><span class="expand" aria-hidden="true">↗</span></a>
        <div class="caption"><span class="letter">{a}</span><div><h2>{esc(d['name'])}</h2><small>{esc(d['cue'])}</small></div>{mark}</div>
        </article>"""
def story(a,d):
    return f"""<article class="story {a}">
        <div class="tag"><span class="letter">{a}</span>{esc(d['accent'])}</div>
        <h3>{esc(d['name'])}</h3>
        <p class="history">{esc(d['story'])}</p>
        {pairs([('At a distance',d['read']),('Main risk',d['risk']),('Wear',d['wear'])])}
        <details><summary>Parts and materials</summary>{pairs(d['parts'])}</details>
        <details><summary>References and changes</summary>{pairs(d['refs'])}</details>
        </article>"""
def make():
    assert all(s['story'].count('.')==2 and len(s['refs'])>=3 for s in STUDIES.values())
    tmpl=(K/'scripts/review_template.html').read_text(encoding='utf-8')
    fields=dict(PORTRAITS=''.join(portrait(a,d) for a,d in STUDIES.items()),STORIES=''.join(story(a,d) for a,d in STUDIES.items()),
        RECOMMEND=esc(RECOMMEND),SHARED=pairs(SHARED),CREDIT=esc(CREDIT),FLAGS=table(FLAGS,'metrics'),SCALE=esc(NOTES[0][1]),
        DISTANCE=esc(NOTES[1][1]),CAMERA=esc(NOTES[2][1]),CONTACTS=table(CONTACTS,'contacts'),METHOD=esc(NOTES[3][1]),
        MOTION=table(MOTION,'metrics'),MOTIONSOURCE=pairs(NOTES[4:6]),EQUIP=pairs(NOTES[6:9]),LIMITS=esc(NOTES[9][1]),
        TIMELINE=esc(TIMELINE),GUIDE=pairs(GUIDE),VIEWS=json.dumps(VIEWS,ensure_ascii=False),NAMES=json.dumps({k:d['name']for k,d in STUDIES.items()}))
    for k,v in fields.items():
        assert '@@'+k+'@@' in tmpl,k
        tmpl=tmpl.replace('@@'+k+'@@',v)
    assert '@@' not in tmpl
    (K/'README.md').write_text(markdown(),encoding='utf8')
    (K/'REVIEW.html').write_text(tmpl,encoding='utf8')
    print('Built offline review and notes for',len(STUDIES),'knights and',len(VIEWS),'views per study')
if __name__=='__main__':make()
