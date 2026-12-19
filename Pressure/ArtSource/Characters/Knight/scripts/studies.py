"""Authored notes shared by the local viewer and the plain-text handoff."""
STUDIES={
'A':dict(
    name='The Bell Warden',accent='Faded cochineal',cue='One high shoulder',
    story=('The Warden counted the dead at dusk with one stroke of the gate bell for each name. '
           'When the gate fell, he bound a strip of the broken rim to his left shoulder and went on counting.'),
    read='A clipped arc rises above the left shoulder. A pointed chin, long breast flutes and two uneven red tails draw the eye down the centre.',
    risk='The sword stop is easy to pick out from the front. Its outer edge sits well off the body, and the inner edge can catch the chest as the arm crosses it.',
    wear='A notch runs into a split in the bell rim. Three staples bridge the crack, and lighter metal shows where a blade rode along the lip.',
    parts=[
        ('Head','Blackened and blued steel close helm with a ridged crown, folded chin, pin hinges and a dark hood.'),
        ('Shoulders','Three sliding plates on the left, two on the right. A cracked steel sword stop has a brass lip and copper repairs. Round plates cover the front of each arm opening.'),
        ('Torso','Six chased ribs converge at the waist of the blackened breastplate. A low steel throat guard sits under a tight red wrap.'),
        ('Below the belt','Three pointed plates hang over each thigh. Two unequal strips of red wool end above the knee bowls. The shin plates have raised flutes.')],
    refs=[
        ('01.03 · Knight class, DS3','Used its compact spacing between plates. Lengthened the central breast ridges and raised only the left shoulder.'),
        ('02.01 / 03.12 · Black Knight studies, DS1','Used the sequence of wrist and finger overlaps. Gave each digit three small scales and left the palm flexible.'),
        ('04.03 · Undead knight, DS1','Used the broken rhythm of the hem. Cut it into two short, independent strips with unequal wear.'),
        ('06.02 · Dragon Tooth and stone shield, DS1','Used the idea of a visible field repair. Replaced the chain with three small staples on a split bell rim.')]),
'B':dict(
    name='The Fordkeeper',accent='River green',cue='A turned steel brim',
    story=('The Fordkeeper took a brass token from every passenger on the order’s ferry. '
           'When the abbey flooded, she gave the last boat to the people on the bank and pinned its final fare to her sash.'),
    read='The brim makes a horizontal line of shadow across the head. Four low shoulder plates on each side leave space around it, and a green diagonal crosses the rounded chest.',
    risk='When an arm rises beside the head, the brim passes close to the forearm. The turn over the sword hand and the shortened rear lip are the critical cuts to preserve.',
    wear='A hard knock has turned down one corner of the brim. The opposite cheek and the left shin are stitched with copper where the plate split.',
    parts=[
        ('Head','Blackened bowl, rolled steel brim with an asymmetric turn, dark face plate with offset air slots, three rubbed lines at the nape.'),
        ('Shoulders','Four narrow steel overlaps per side with exposed rivets. A dull brass ferry token pins the sash high on the left.'),
        ('Torso','Globose blackened breastplate with three sloping lower bands. A river-green wool scarf and woven sash cross the front.'),
        ('Below the belt','Four short bands guard each thigh, with brass pins along the bottom. Two frayed green tabs hang at the hips and leave the spine clear.')],
    refs=[
        ('01.05 · Sir Vilhelm, DS3','Used the lean plate proportions. Lowered the shoulder stack and moved the drape to a diagonal across the chest.'),
        ('03.06 · Horace the Hushed, DS3','Used the quiet face plane. Added an angled brim, a narrow through-slot and vents confined to one cheek.'),
        ('02.07 · Main hero, back, DS2','Used the routing of load-bearing straps. Moved the coloured band to the front and reserved the lower back for the Shoto.'),
        ('04.02 · Warrior class, DS3','Used the contrast of wraps against exposed mail. Restricted the cloth to river green and split it at both hips.'),
        ('03.10 · Sunset helm variants, DS3','Used the flared edge around the brow. Turned the right side up over the sword and closed the lower face.')]),
'C':dict(
    name='The Last Witness',accent='Washed woad',cue='A split standing collar',
    story=('The Witness carried sealed pardons from the court to the scaffold. '
           'When the order torched its own archive, they locked the last pardon behind their breastplate and broke the chain of office.'),
    read='Two standing leaves frame a flat-topped helm. The same tall shape repeats in the chest door, the squared thigh plates and the single blue panel at the belt.',
    risk='The collar occupies the space needed by the shoulders and the turning helm. It is the hardest of the three to carry through a mantle or high swing.',
    wear='A rough copper repair interrupts one edge of the chest door. The chain ends in a worn seal, and the left shoulder stole has torn away at both ends.',
    parts=[
        ('Head','Squared steel great helm with a rolled brow, flat top, vertical breathing slots and a black inner hood.'),
        ('Shoulders','Two broad scalloped plates per side. A brass-bound split steel collar stands behind the helmet. A short woad-dyed stole is pinned to the left cap.'),
        ('Torso','Dark steel shell, raised central door with two copper closures, short brass chain and seal weight.'),
        ('Below the belt','Two squared tasset plates per thigh, blued shin plates and one offset blue wool strip. The rear belt is bare over the sheath line.')],
    refs=[
        ('03.09 · Hawkeye Gough, DS1','Used the box-like head mass. Narrowed it to the skull and opened a horizontal eye slit above a new barred lower face.'),
        ('05.02 · Gundyr, DS3','Used the taper from chest to lower leg. Kept the measured shoulders and put the visual weight into two thin collar leaves.'),
        ('04.05 · Cathedral Knight, DS3','Used the weight and staining of ceremonial cloth. Reduced it to a short folded stole and a single belt strip.'),
        ('02.04 · Firelink armour set, DS3','Used the contrast between rigid and damaged metal. Localised the damage along a fastened breast seam and the right shoulder.'),
        ('06.01 · Dragonslayer axe and shield, DS3','Used rubbed high edges against pitted recesses. Repeated the edge finish along the collar and omitted the shield ornament.')])
}
SHARED=[
    ('Foundation','A charcoal padded gambeson and hose fill the joints. Dark steel mail covers the neck, seat and split skirt.'),
    ('Arms and hands','Upper-arm plates, elbow cups, a right steel vambrace and a lift-out left wrist cover over stitched hide. Each hand has a leather palm, cuff, three back plates and three scales per digit.'),
    ('Waist and back','Steel waist overlaps, an oiled leather belt with a creased end, brass buckle and loops, paired leather back braces and sliding thigh mounts.'),
    ('Legs and feet','Steel thigh and shin shells, knee bowls with side wings, leather straps and buckles, articulated steel shoe plates over dark hide and welted soles.'),
    ('Finish','Pits break up the blackening. Copper repairs and tarnished brass fittings sit against rubbed steel edges. Cloth frays and hardware are separate geometry.')]
VIEWS=[
    ('three_quarter','Three-quarter','The same shallow downward view for all three suits. The left shoulder is nearer the camera.'),
    ('front','Front','Compare the head opening, shoulder height and shape of the breastplate.'),
    ('side','Side','The knight’s left side faces the camera. Look at the nape, arm and depth of the chest.'),
    ('back','Back','Look for the open line across the lower back where the Shoto sheath sits.'),
    ('silhouette','Silhouette','Black on white at a common scale. Ignore the cloth colour and look at the outline.'),
    ('10m','10 m','A level 120° horizontal view at 1920 × 1080. Each window shows the centre of the full image at one image pixel per CSS pixel.'),
    ('slide','Slide','Frame 2 retains the tucked head from the original slide at 3.75 s. Look at the jaw and the folded right leg.'),
    ('slide_lift','Slide lift','Frame 10 tests a raised sight line in Blender. Only the neck and head rotations change from frame 2.'),
    ('wall','Wall run','Frame 3 is a hand-posed left-foot plant. The darker plane marks the wall.'),
    ('overhead','Overhead','Frame 4 tests a two-handed swing with the existing full-size greatsword.'),
    ('crouch','Crouch','Frame 5 uses the deep crouch at the start of the idle clip. Inspect the belt and back of the knees.'),
    ('mantle','Mantle','Frame 6 uses a compact point in the mantle at 0.65139 s. The ledge is omitted to expose the joints.'),
    ('reach','Grapple reach','Frame 7 shows the straight left arm with the removable wrist cover lifted away. The launcher is a hidden fit guide.'),
    ('guard','Shoulder guard','Frame 8 places the existing greatsword beside the right shoulder. Look at the blade, brim and crossed forearms.'),
    ('bind','Bind','Frame 9 is the rest position measured from Player.blend. The original skeleton and mannequin can be revealed in Blender.'),
    ('10m_slide','10 m slide','Native centre crop of the slide at 10 m. Open the full frame to see its size on a 1080p display.'),
    ('10m_wall','10 m wall run','Native centre crop of the wall plant at 10 m. The wall is omitted for the distance check.'),
    ('10m_overhead','10 m overhead','Native centre crop of the high swing at 10 m with the existing sword.')]
