"""Six more hand-posed stills on the original Stage 1 skeleton. Coordinates in cm."""
from pathlib import Path
import sys,bpy,math
import numpy as np
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import poses as rig
from poses import X,Y,Z,I,V,Matrix,Q,rad,rx,ry,rz,pair,turn,axes,mtx,K,ART
from forms import clamp,unit
from harness import fit
from render_stage1 import pts_of
POSE_DIR=K/'Pose_Studies'
BASE=K/'Pressure_Knight_Stage1.blend'
SAVE=POSE_DIR/'Pressure_Knight_Poses.blend'
SHOTS={
    11:('vigil','Vigil',24,5,(1540,1760)),
    12:('sprint','Full tilt',60,1,(1600,1760)),
    13:('crosscut','Crosscut',12,9,(2112,1376)),
    14:('watch','Rear watch',153,4,(1380,1820)),
    15:('oath','The oath',-20,3,(1360,1820)),
    16:('kick','Flying kick',42,-1,(1860,1632)),
}
def initialise():
    global H,foot_deltas,knee_deltas,blade
    assert bpy.app.background and bpy.app.version[:3]==(5,3,1)
    assert Path(bpy.data.filepath).resolve()==BASE
    rig.rig=bpy.data.objects['root']
    rig.bones=rig.rig.data.bones
    H=rig.H={b.name:b.head_local.copy() for b in rig.bones}
    with bpy.data.libraries.load(str(K.parent/'Player/Player.blend'),link=False) as (src,dst):
        dst.objects=['Player_Grip_Kusa']
    sample=dst.objects[0]
    rig.GRIP={b.name:b.matrix_basis.to_quaternion().normalized() for b in sample.pose.bones}
    bpy.data.objects.remove(sample,do_unlink=True)
    sc=bpy.data.scenes[1]
    bpy.context.window.scene=sc
    sc.frame_set(9)
    dg=bpy.context.evaluated_depsgraph_get()
    def relative(co,zone):
        return np.concatenate([pts_of(o.evaluated_get(dg),o.evaluated_get(dg).matrix_world)*100
                 for o in sc.objects if o.get('zone')==zone and o.get('fit').endswith(co[-1])])-np.array(H[co])
    foot_deltas={l:relative('foot_'+l,'foot') for l in 'lr'}
    knee_deltas={l:relative('calf_'+l,'knee') for l in 'lr'}
    blade=np.array([v.co[:] for v in sc.objects['FIT  /  Greatsword'].data.vertices])*100
    for f,(_,name,*_) in SHOTS.items():
        assert len(rig.POSES)==f-1
        rig.POSES.append(name)
    return sc
def sole(l,q):
    return -float(np.min(foot_deltas[l]@np.array(q.inverted()@Z)))
def rotation_of_blade(d,edge):
    d=unit(d)
    n=unit(d.cross(V(edge)))
    return Matrix((d,-n.cross(d),-n)).transposed()
class Sitting(rig.Position):
    def solve(self,a,b,c,target,pole,twist=0,other=0):
        v0=self.at(a)
        disp=V(target)-v0
        length=disp.length
        n=unit(disp)
        a0=(H[b]-H[a]).length
        a1=(H[c]-H[b]).length
        reach=min(length,a0+a1-.06)
        if length>reach+.03:print('LIMIT',self.frame,a,round(length-reach,3),flush=True)
        x=(a0*a0+reach*reach-a1*a1)/(2*reach)
        y=math.sqrt(max(0,a0*a0-x*x))
        toward=unit(V(pole)-n*n.dot(V(pole)))
        joint=v0+n*x+toward*y
        self.segment(a,b,joint-v0,twist)
        self.segment(b,c,v0+n*reach-joint,other)
    def foot(self,s,xy,rot,out=.3,twist=0):
        l=pair(s)
        target=V((xy[0],xy[1],sole(l,rot)))
        self.solve('thigh_'+l,'calf_'+l,'foot_'+l,target,(out*s,-1,.04),twist,twist)
        self.rot['foot_'+l]=rot
    def place_hand(self,s,wrist,fingers,ulnar,pole,tw=0):
        l=pair(s)
        tag='hand_'+l
        fw=H['middle_01_'+l]-H[tag]
        across=H['pinky_01_'+l]-H['index_01_'+l]
        q=(axes(V(fingers),V(ulnar))@axes(fw,across).transposed()).to_quaternion()
        self.solve('upperarm_'+l,'lowerarm_'+l,tag,wrist,pole,0,tw)
        self.rot[tag]=q
    def vigilsword(self):
        # Reverse the right grip. The index rests nearer the pommel in this stance.
        d=unit((-.07,-.12,-1))
        edge=unit((.019,-1,.115))
        ori=rotation_of_blade(d,edge)
        grip=V((-21.5,-42,0))
        grip.z=-float((blade@np.array(ori[2])).min())+.55*d.z
        self.weapon=Matrix.Translation((grip-d*.55)*.01)@ori.to_4x4()
        fw=H['middle_01_r']-H['hand_r']
        across=H['pinky_01_r']-H['index_01_r']
        palm=unit(fw.cross(across))
        q=(axes(V((.36,-1,.15)),d)@axes(fw,across).transposed()).to_quaternion()
        w=grip-q@(fw*.686+palm*4.09)
        self.solve('upperarm_r','lowerarm_r','hand_r',w,(-1,.12,-1.04))
        self.rot['hand_r']=q
        self.close_digits('r',-1,grip+3.50*d,-d,q)
        self.curls['r']=1
        # The other hand hangs open by the bent knee.
        for b in rig.bones:
            if b.name.endswith('_l') and b.name.startswith(('index_0','middle_0','thumb_0','pinky_0','ring_0')):
                q0=rig.only_rot(b.matrix_local)
                v=I.slerp(rig.GRIP[b.name],.37)
                self.rot[b.name]=self.rot_of(b.parent.name)@q0@v@q0.inverted()
    def design(self,f):
        q=self.rot
        if f==11:
            self.root=V((0,-1,54))
            self.spine(rz(-7)@rx(2),rz(5)@rx(15),rz(-9)@rx(29))
            # Plant knee, rear boot and leading sole on the same plane.
            boot=rz(-11)@rx(148)
            direction=unit((-.113,-.08,-1))
            knee='calf_r'
            self.leg(-1,direction,(-.13,1,.025),boot,-3)
            for i in range(6):
                p=self.at(knee)
                lean=self.rot_of('thigh_r').slerp(self.rot_of(knee),.51)
                self.root.z-=float(p.z+(knee_deltas['r']@np.array(lean.inverted()@Z)).min())
                z=(sole('r',boot)-self.at(knee).z)/(H['foot_r']-H[knee]).length
                shin=V((-.13,math.sqrt(max(.01,1-z*z-.13**2)),z))
                self.leg(-1,direction,shin,boot,-3)
            self.foot(1,(23,-52),rz(7),.27,3)
            q['clavicle_l']=rz(-8)@q['spine_05']
            q['clavicle_r']=rz(10)@q['spine_05']
            bend=self.at('calf_l')
            self.place_hand(1,bend+V((2.65,4.4,16.97)),(.32,-1,-.13),(.94,.32,.05),(.83,.34,-1))
            self.vigilsword()
        elif f==12:
            self.root=V((0,-1,84))
            self.spine(rz(-13)@rx(5),rz(22)@ry(-7)@rx(33),rz(4)@rx(9))
            self.leg(1,(.19,-1,-.17),(-.04,.33,-1),rz(2)@rx(22),-4)
            boot=rz(-8)@rx(51)
            self.leg(-1,(-.08,.49,-1),(-.09,.97,-.68),boot,4)
            self.root.z+=sole('r',boot)-self.at('foot_r').z
            self.arm(1,(.35,1,-.48),(.09,.27,-1),26,rx(4),-7)
            self.arm(-1,(-.26,-1,-.59),(.46,-.83,.90),-42,rx(-5),-4)
            self.raise_fist((.52,-.78,.98))
            self.curls={'l':.65,'r':1.15}
        elif f==13:
            self.root=V((0,-.4,73.7))
            self.spine(rz(8)@rx(3),rz(-32)@ry(-6)@rx(17),rz(-35)@rx(7))
            self.foot(-1,(-38,-43),rz(-27),.67,-9)
            self.foot(1,(42.5,35),rz(41)@rx(5),.5,7)
            q['clavicle_l']=rz(-15)@q['spine_05']
            q['clavicle_r']=rz(22)@q['spine_05']
            d=unit((-.88,-.48,-.115))
            edge=unit((.48,-.86,-.39))
            n=unit(d.cross(edge))
            plane=Matrix((n,-d,-n.cross(d))).transposed().to_quaternion()
            self.carry(0,V((-13,-57.65,104)),plane)
            self.solve('upperarm_l','lowerarm_l','hand_l',self.at('hand_l'),(.45,.33,-1.12))
        elif f==14:
            self.root=V((0,0,92.7))
            self.spine(rz(-13)@ry(-3),rz(30)@rx(6),rz(60)@rx(1))
            self.foot(1,(16,-13),rz(5),.21)
            self.foot(-1,(-25,26),rz(-37)@rx(8),.57,-13)
            self.arm(1,(.71,.36,-1),(.52,-.3,-1),-14,rz(8),-4)
            anchor='spine_02'
            T=mtx(q[anchor],(self.at(anchor)-q[anchor]@H[anchor])*.01)@mtx(ry(math.degrees(math.atan(.15))),V((-.28,.15,1.04)))
            d=T.to_3x3()@X
            grip=T.translation*100-d*3.3
            fw=H['middle_01_r']-H['hand_r']
            across=H['pinky_01_r']-H['index_01_r']
            inside=unit(fw.cross(across))
            hand=(axes(V((0,.51,-1)),-d)@axes(fw,across).transposed()).to_quaternion()
            wrist=grip-hand@(fw*.71+inside*4.29)
            self.solve('upperarm_r','lowerarm_r','hand_r',wrist,(-1,.34,.25))
            q['hand_r']=hand
            self.shoto=(grip-d*3.5,d,hand)
            self.curls={'l':.29,'r':.45}
        elif f==15:
            self.root=V((0,0,95))
            self.spine(rz(-5),rz(10)@rx(4),rz(4)@rx(21))
            self.foot(1,(21,6),rz(7),.16)
            self.foot(-1,(-20,-8),rz(-9),.19)
            q['clavicle_r']=rz(17)@q['spine_05']
            self.place_hand(-1,(.3,-29.5,132.2),(.79,.095,.62),(.59,-.08,-.76),(-1,-.58,-1.23),-14)
            self.arm(1,(.49,.13,-1),(.12,-.49,-1),22,rx(1))
            self.curls={'l':.39,'r':1.04}
        elif f==16:
            self.root=V((0,-2,94))
            self.spine(rz(23)@rx(-25),rz(-12)@ry(12)@rx(-22),rz(-6)@ry(6)@rx(-3))
            self.leg(-1,(-.28,-1,.32),(.006,-1,.045),rz(-14)@rx(-67),4)
            self.leg(1,(.65,-.56,-.72),(.15,.99,-.26),rz(31)@rx(61),26)
            self.arm(-1,(-.78,-1,-.34),(.26,-.80,.91),-47,rx(-13),-11)
            self.arm(1,(1,.77,.12),(.67,.82,-.46),32,rz(-4),-5)
            self.raise_fist((.24,-.94,.85))
            self.curls={'l':.22,'r':1.16}
        else:raise KeyError(f)
    def raise_fist(self,direction):
        fw=H['middle_01_r']-H['hand_r']
        across=H['pinky_01_r']-H['index_01_r']
        self.rot['hand_r']=(axes(V(direction),V((-.25,-.73,-.73)))@axes(fw,across).transposed()).to_quaternion()
    def finalise(self):
        super().finalise()
        if self.frame==14:
            # Keep the relaxed left hand. Fit the right fingers to the short grip.
            self.weapon=Matrix.Identity(4)
            self.close_digits('r',-1,*self.shoto)
            for finger,angle in (('middle',-5.25),('pinky',-4.5),('index',-3.25),('ring',-3.85)):
                for j in range(1,4):
                    tag=finger+'_0'+str(j)+'_r'
                    self.rot[tag]=Q(self.shoto[1],rad(angle))@self.rot[tag]
            super().finalise()
            self.weapon=None
