"""Shared decision text. References use board number and cell number."""
from studies import STUDIES,SHARED,VIEWS
from pathlib import Path
import json
K=Path(__file__).resolve().parents[1]
def get(name):
    return json.loads((K/'checks'/name).read_text(encoding='utf8'))
fit={a:get('fit_'+a+'.json') for a in 'ABC'}
motion=get('motion_fit.json')
launch=get('launcher.json')
src=get('source.json')
verified=get('verified.json') if (K/'checks/verified.json').exists() else None
def peak(a):
    return max(i['peak_cm'] for i in fit[a]['At ease']['distance_to_nearest_body_surface_cm'].values())
def count(a,clip,terms):
    return sum(1 for pairs in motion[a][clip]['at_seconds'].values() if any(t in pairs for t in terms))
def tallest(a):
    return fit[a]['Bind']['dimensions_cm'][2]
def width(a):
    return fit[a]['Bind']['dimensions_cm'][0]
def project(a):
    return f"{verified['studies'][a]['projected_pixels_10m']:.1f}" if verified else '≈103'
def flag_row(a):
    prop={'A':'Left sword stop','B':'Brim','C':'Standing collar'}[a]
    return [a,f'{tallest(a):.2f} cm',f'{width(a):.2f} cm',prop,f'{peak(a):.2f} cm',project(a)+' px']
FLAGS=[['Study','Height in bind','Width in bind','Watch at rest','Peak distance','Height at 10 m']]+[flag_row(a) for a in STUDIES]
RECOMMEND=('B has the clearest head shape at 10 m and the smallest peak distance from the mannequin. '
           'Its low shoulders leave the sword path open, and the shortened rear brim cleared the throat and chest across all 25 mantle samples. '
           'The first fit problem to address is the tucked slide.')
CONTACTS=[
    ['Pose','A · Bell Warden','B · Fordkeeper','C · Last Witness'],
    ['Slide · 2','Chin crosses chest and throat guard. Right leg straps compress. The stop meets the chest in three other sampled positions.',
     'Chin crosses chest and throat guard. Right thigh strap crosses the shin plate and its strap.',
     'Chin crosses chest, throat guard and collar. Right shoulder enters the collar. The stole meets the chest. Right leg straps compress.'],
    ['Wall run · 3','Wrap tucks into the shoulder edges. No extra hard clash in this still.',
     'Wrap touches the helmet and right shoulder. No extra hard clash in this still.',
     'Both shoulders cross the standing collar. The stole folds into the chest.'],
    ['Overhead · 4','The sword and hand plates clear. The neck wrap touches the throat guard and chin.',
     'The sword, hand plates and brim clear. The chin touches the scarf.',
     'The sword and hand plates clear. Both shoulders and the stole enter the collar.'],
    ['Crouch · 5','Straps cross behind both knees.','Straps cross behind both knees.',
     'Both knee straps cross. The left thigh plate meets the belt and cloth.'],
    ['Mantle · 6','Knee straps compress and the right red tail enters its thigh plate.',
     'Knee straps compress. The rear brim clears the throat guard.',
     'Shoulders and stole enter the collar. The right thigh plate meets the waist. Knee straps compress.'],
    ['Grapple · 7','The raised arm brushes the neck wrap. See the launcher test below.',
     'The arm straightens clear of the brim. See the launcher test below.',
     'The collar catches the shoulders and stole. The right elbow reaches the shoulder plate.'],
    ['Guard · 8','The blade clears the helmet and shoulders.',
     'The blade clears the turned brim. The left cuff and forearm meet the sash.',
     'The blade clears. The right shoulder crosses the collar and the stole meets the chest.'],
    ['Slide lift · 10','The jaw clears. Right straps still overlap.','The jaw clears. Right straps still overlap.',
     'The jaw clears. The collar still catches the right shoulder. Right straps overlap.']]
MOTION=[['Contact across samples','A','B','C']]
for clip,label,pairs in [
    ('Slide','Slide · helmet with breast or gorget',['chest / helm','gorget / helm']),
    ('Slide lift','Adjusted slide · same test',['chest / helm','gorget / helm']),
    ('CrouchIdle','Crouch · thigh strap with shin',['shin_l / thigh_strap_l','shin_r / thigh_strap_r']),
    ('Mantle','Mantle · thigh plate with belt or waist',['belt / tasset_l','belt / tasset_r','fauld / tasset_l','fauld / tasset_r']),
    ('Mantle','Mantle · elbow with shoulder',['elbow_l / pauldron_l','elbow_r / pauldron_r']),
    ('Mantle','Mantle · collar or stop with shoulder or chest',['collar / pauldron_l','collar / pauldron_r','chest / stop_l']),
    ('Mantle','Mantle · thigh or hanging plate with breast',['chest / thigh_l','chest / thigh_r','chest / tasset_l','chest / tasset_r'])]:
    MOTION.append([label]+[str(count(a,clip,pairs))+' / '+str(motion[a][clip]['samples']) for a in STUDIES])
NOTES=[
 ('Scale and silhouette',
  'Player.blend supplies SKM_Manny_Simple.001 with 48,705 vertices. In bind the mannequin measures 180.54 cm from sole to crown and 110.87 cm across the extended hands. The armature keeps the source parent, 0.01 conversion, 88 bone names, hierarchy and rest transforms. Armour adds a shell around that body.'),
 ('Reading the distances',
  'Peak distance is the largest sampled distance from a suit vertex to the nearest mannequin surface in the standing pose. It can include spaces over the neck and shoulders. Use it to flag outline risks. Gameplay hitboxes were not measured. Also watch A’s left cloth at 8.35 cm, B’s sash pin at 7.92 cm and C’s stole at 9.96 cm.'),
 ('Camera',
  'The neutral front, side, rear and silhouette use one orthographic scale. The 10 m views use a level perspective camera at 1920 × 1080 and the project’s 120° horizontal world FOV. The standing camera is 1.626 m above the reference plane and 10 m from the character origin. Action distances use the centre of each pose. The first-person arms use a separate view.'),
 ('Interpreting contact',
  'The tests compare triangles on selected moving parts at discrete positions. Shoulders deliberately lap the breastplate. Wraps and loose hems can enter adjacent surfaces in these rigid studies. The table identifies the important crossings. The raw checks count pairs of triangles. They do not measure penetration depth or severity. A clear sample cannot prove clearance through a whole animation.'),
 ('Motion sources',
  'Read-only world-space bone samples came from A_Slide at 3.75 s, A_CrouchIdle at 0 s and A_Mantle at 0.65139 s. The main slide retains the source head tuck. Frame 10 blends neck_01, neck_02 and head orientations 70% toward spine_04, with the same pelvis and limbs. This is a Blender fit proposal. The wall plant, overhead, straight reach, shoulder guard and relaxed stance were posed by hand.'),
 ('Additional samples',
  'Nine slide, five crouch and 25 mantle samples were checked as rigid pieces with root motion disabled. The same nine slide samples were also checked with the proposed lift. Each table entry counts times with any listed crossing. Cloth deformation and finger curl are excluded from this extra pass. The brief high-leg contacts during the mantle can occur outside the rendered instant.'),
 ('Greatsword',
  'The existing AshenForge greatsword is shown at full scale in frames 4 and 8. Its blade and hilt cleared all three suits, including both gauntlets. The right hand uses the +3.5 cm grip. The support centre is at −5.67 cm along the weapon, 1.17 cm beyond the nominal −4.5 cm socket. The hidden Manny hand surface enters the grip. These gloves replace that surface visually in the blockout.'),
 ('Shoto sheath',
  'The existing sheath clears the tested shells in all ten stills. Its guide uses the lower-back placement in PressureArsenalComponent.cpp, attached to spine_02 from bind. Runtime pinning depends on the pose at first attachment. The draw and return path has not been tested.'),
 ('Grapple',
  'The L3 guide uses lowerarm_l, 12 cm along bone X and 90° roll. The stock housing crosses Manny, the underbracer and elbow. The barrel and hook reach the glove, cuff and fingers. With the left cover removed, 4.75 cm along the device’s local +Z was the first sampled lift that cleared the rigid parts at full extension in 0.25 cm steps. The straps still intersect. The hidden stock launcher also meets the right glove in the two-handed overhead pose if both items are present. No game offset changed.'),
 ('What remains unverified',
  'These are blockouts with rigid attachments, a few sliding supports and keyed cloth edges. No final skin weights, cloth simulation, continuous animation playback, first-person sight line, live multiplayer hit test or performance test was run. No knight was imported into Unreal. Only the existing assets and sampled landmarks were inspected.')]
GUIDE=[
 ('01–03','Pick a knight in Blender’s Scene menu. Scene 00 shows three instances of those studies. The left and right arrows step through the fitting poses.'),
 ('00','In an individual scene, turn on overlays and reveal the reference mesh and armature with the Outliner eyes. Frame 9 shows the original bind pose.'),
 ('04–06','Collection 04 contains the lift-out left wrist cover and its bindings. Hide both for the frame 7 render setup. Collections 05 and 06 isolate the left and right hands.'),
 ('10','All short cloth is grouped separately. The two ends of each belt strip follow the waist and the leg through keyed shapes.'),
 ('80','Reveal the existing wire guides to inspect the Shoto sheath, L3 grapple or greatsword. The sword is positioned only on frames 4 and 8. The equipment is included for scale and contact tests.'),
 ('90','The neutral studio is hidden in the viewport. The camera and light rigs are set up for the comparison renders.')]
TIMELINE='1 At ease  ·  2 Slide  ·  3 Wall run  ·  4 Overhead  ·  5 Crouch  ·  6 Mantle  ·  7 Grapple  ·  8 Guard  ·  9 Bind  ·  10 Slide lift'
CREDIT=('The reference numbers identify the board and image in KnightMoodBoards/README.md. The artwork belongs to FromSoftware and its publishers. '
        'Board 07, images 01–03, informed the slight bow, cool rim and warm side light across all three. Each suit uses original geometry and procedural preview colours. No reference pixels or emblems are embedded.')
