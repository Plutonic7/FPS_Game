"""Ten static fitting positions. Only the existing armature is posed.
All internal modelling coordinates are cm in Player.blend's axes.
No IK chain, retarget asset, skin weights or new deformation bones are added.
"""
import json, math
from math import sin,cos,radians as rad
from pathlib import Path
from mathutils import Matrix, Vector as V, Quaternion as Q
import bpy
K = Path(__file__).resolve().parents[1]
ART = K.parents[1]
POSES = ['At ease', 'Slide', 'Wall run', 'Overhead', 'Crouch', 'Mantle', 'Grapple', 'Guard', 'Bind', 'Slide lift']
source = json.loads((K / 'checks/pose_landmarks.json').read_text())
X, Y, Z = V((1,0,0)),V((0,1,0)),V((0,0,1))
I = Q()
def rx(a):return Q(X,rad(a))
def ry(a):return Q(Y,rad(a))
def rz(a):return Q(Z,rad(a))
def axes(a,b):
    a = a.normalized()
    c = a.cross(b).normalized()
    return Matrix((a,c.cross(a),c)).transposed()
def turn(a,b): return V(a).normalized().rotation_difference(V(b).normalized())
def pair(s):return 'l' if s==1 else 'r'
def from_engine(q):return Q((q[3],-q[4],q[5],-q[6])).normalized()
def point(x):return V((x[0],-x[1],x[2]))
def mtx(q,t):return Matrix.Translation(t) @ q.to_matrix().to_4x4()
def only_rot(m):return m.to_3x3().normalized().to_quaternion()
def four(m):return m.to_4x4()
def load_reference(scene):
    global rig, body, bones, H, GRIP
    assert bpy.app.version[:3] == (5,3,1), bpy.app.version_string
    c = bpy.data.collections.new('00  /  Player  •  source and pose controls')
    scene.collection.children.link(c)
    with bpy.data.libraries.load(str(K.parent/'Player/Player.blend'),link=False) as (src,dst):
        dst.objects = ['root','SKM_Manny_Simple.001','Player_Grip_Kusa']
    rig, body, sample = dst.objects
    # The original 0.01 scene conversion lives on a parent empty. Link it explicitly,
    # or Blender purges the zero-user parent on save and reloads the suit 100x too big.
    assert rig.parent and rig.parent.type=='EMPTY'
    for ob in (rig.parent,rig,body,sample):c.objects.link(ob)
    body.data.materials.clear()  # Hidden wire only. Drop the FBX's unavailable source maps.
    bpy.context.view_layer.update()
    assert body.parent == rig and len(rig.data.bones)==88
    assert not rig.animation_data
    bones=rig.data.bones
    H={b.name:b.head_local.copy() for b in bones}
    GRIP={b.name:b.matrix_basis.to_quaternion().normalized() for b in sample.pose.bones}
    bpy.data.objects.remove(sample,do_unlink=True)
    rig.hide_render=True
    rig.display_type='WIRE'
    rig.show_in_front=False
    rig.data.display_type='STICK'
    body.hide_render=True
    body.display_type='WIRE'
    body.show_wire=False
    body.color=(0.08,0.53,0.66,1)
    body['Guide']='Reference only. Use the Outliner eye to compare to the original Manny wire.'
    rig['Guide']='The 88 original bones. Discrete fit poses 1–10. Mesh shells use rigid attachments.'
    info={'reference':'../Player/Player.blend','armature':rig.name,'mesh':body.name,
          'unit_scale':scene.unit_settings.scale_length, 'armature_scale':list(rig.matrix_world.to_scale()),
          'conversion_parent':rig.parent.name,
          'vertex_count':len(body.data.vertices)}
    pts=[body.matrix_world@v.co*100 for v in body.data.vertices]
    info['bounds_cm']=[[round(f(p[i] for p in pts),5) for i in range(3)] for f in (min,max)]
    info['height_cm']=info['bounds_cm'][1][2]-info['bounds_cm'][0][2]
    info['bones']={b.name:{'parent':b.parent.name if b.parent else None,'head_cm':list(b.head_local),'tail_cm':list(b.tail_local),'matrix':[list(row) for row in b.matrix_local]} for b in bones}
    info['max_landmark_error_cm']=max((point(x)-H[n]).length for n,x in source['rest'].items() if n in H)
    assert info['max_landmark_error_cm']<.002
    (K/'checks/source.json').write_text(json.dumps(info,indent=1),encoding='utf8')
    return c

def gamepose(name):
    frame=source[name][1]
    q={n:from_engine(a) @ from_engine(source['rest'][n]).inverted() for n,a in frame.items() if n in H}
    return point(frame['pelvis']),q

class Position:
    def __init__(self,f):
        self.frame=f
        self.root=H['pelvis'].copy()
        self.rot={}
        self.curls={'l':.32,'r':.38}
        self.weapon=None
        self.wall=None
        self.offset=V()
        self.design(f)
        self.finalise()
    def rot_of(self,n):
        if n in self.rot:return self.rot[n]
        b=bones[n].parent
        return self.rot_of(b.name) if b else I
    def at(self,n):
        if n=='pelvis':return self.root.copy()
        parent=bones[n].parent
        if not parent:return H[n].copy()
        return self.at(parent.name)+self.rot_of(parent.name)@(H[n]-parent.head_local)
    def segment(self,a,b,vec,twist=0,base=I):
        vec=V(vec).normalized()
        self.rot[a]=Q(vec,rad(twist)) @ turn(base@(H[b]-H[a]),vec) @ base
    def spine(self,pelvis,chest,head):
        self.rot['pelvis']=pelvis
        for i,t in enumerate((.19,.37,.60,.86,1),1):
            self.rot['spine_%02d'%i]=pelvis.slerp(chest,t)
        self.rot['neck_01']=chest.slerp(head,.48)
        self.rot['neck_02']=chest.slerp(head,.83)
        self.rot['head']=head
    def leg(self,s,up,low,boot,twist=0):
        l=pair(s)
        self.segment('thigh_'+l,'calf_'+l,up,twist)
        self.segment('calf_'+l,'foot_'+l,low,twist)
        self.rot['foot_'+l]=boot
    def arm(self,s,up,low,twist=0,wrist=I,ut=0):
        l=pair(s)
        self.segment('upperarm_'+l,'lowerarm_'+l,up,ut)
        self.segment('lowerarm_'+l,'hand_'+l,low,twist)
        self.rot['hand_'+l]=wrist@self.rot['lowerarm_'+l]
    def carry(self,angle,fist,plane):
        # Model X is along the blade. The grip centres are 8 cm apart in PressureArsenal.h.
        d=plane@V((0,-cos(rad(angle)),sin(rad(angle))))
        edge=plane@V((0,-sin(rad(angle)),-cos(rad(angle))))
        orient=Matrix((d,-edge,-(plane@X))).transposed()
        origin=fist-d*3.5
        self.weapon=Matrix.Translation(origin*.01) @ orient.to_4x4()
        for s in [-1,1]:
            l=pair(s)
            u,e,w=('upperarm_'+l,'lowerarm_'+l,'hand_'+l)
            fw=H['middle_01_'+l]-H[w]
            across=H['pinky_01_'+l]-H['index_01_'+l]
            palm=fw.cross(across).normalized()*(-s)
            # A small turn about the shaft lets the wrists approach from opposite sides.
            face=Q(d,rad(s*(17 if self.frame==4 else 22)))@edge
            q=(axes(face,-d)@axes(fw,across).transposed()).to_quaternion()
            # Grip_Kusa's guide intersects bare knuckles. Open a little space in the two
            # static sword studies without moving any joints off their source lengths.
            # Slide the supporting hand 1.17 cm down from the nominal second socket
            # and flare the outer two knuckles onto the fluted end of the grip.
            wr=fist-(d*9.17 if s==1 else V())-q@(fw*.686+palm*(4.62 if s==1 else 4.035))
            start=self.at(u)
            reach=wr-start
            D=reach.normalized()
            A=(H[e]-H[u]).length
            B=(H[w]-H[e]).length
            dist=min(reach.length,A+B-.12)
            along=(A*A-B*B+dist*dist)/(2*dist)
            pole=V((.9*s,.38 if self.frame==8 else -.32,-1.15))
            if self.frame==8 and s==1:pole=V((.14,-1.95,-.11))
            bend=(pole-D*D.dot(pole)).normalized()
            elbow=start+D*along+bend*math.sqrt(max(0,A*A-along*along))
            self.segment(u,e,elbow-start,0)
            self.segment(e,w,start+D*dist-elbow,0)
            self.rot[w]=q
            self.curls[l]=1.0
            self.close_digits(l,s,origin,d,q)
    def close_digits(self,l,s,O,axis,handturn):
        # A short tangent on a cylinder for each finger segment. All motion is
        # rotation about a measured knuckle. No translation, stretch or driver.
        center=-5.67 if s==1 else 3.5
        for fi,nm in enumerate(('index','middle','ring','pinky','thumb')):
            prev=handturn
            if s==1 and fi in (2,3):
                # Relax the outer hand over the end cap of the existing pommel.
                base=nm+'_metacarpal_'+l
                tip=nm+'_01_'+l
                seg=handturn@(H[tip]-H[base])
                vec=self.at(tip)-O
                outer=(vec-axis*vec.dot(axis)).normalized()
                prev=turn(seg,seg+outer*(.86 if fi==3 else .18))@handturn
                self.rot[base]=prev
            for j in (1,2,3):
                n=nm+'_0'+str(j)+'_'+l
                start=self.at(n)
                olddir=(H[nm+'_0'+str(j+1)+'_'+l]-H[n]) if j<3 else (H[n]-H[nm+'_02_'+l])
                L=olddir.length if j<3 else (2.28,2.34,2.35,2.11,2.52)[fi]
                p=start-O
                axial=p.dot(axis)
                radius=p-axis*axial
                proj=radius.normalized()
                tan=axis.cross(proj)*(-s)
                landing=center+(2.49,.19,-1.96,-3.83,2.48)[fi]
                rho=2.025+(.96,1,.934,.83,1.18)[fi]*(1-.037*(j-1))
                if s==1 and fi==3:rho+=1.36
                if s==1 and fi==2:
                    rho+=(1.26,1.18,1.32)[j-1]
                    landing+=.25
                if fi==4:
                    tan=-tan
                    rho=(3.35,3.26,3.52)[j-1]
                    landing=center+(2.71,2.67,1.14)[j-1]
                    if s==1:landing-=.42
                along=max(-.42,min(.42,(landing-axial)/L))
                side=math.sqrt(1-along**2)
                slope=min(1,rho/max(radius.length,.01))
                inward=math.sqrt(1-slope**2)
                direction=axis*along+(tan*slope-proj*inward)*side
                self.rot[n]=turn(prev@olddir,direction)@prev
                prev=self.rot[n]
    def design(self,f):
        q=self.rot
        if f in (2,5,6,10):
            self.root,self.rot=gamepose({2:'Slide',5:'CrouchIdle',6:'Mantle',10:'Slide'}[f])
            self.curls={'l':.38 if f in (2,10) else .08,'r':.03}
            if f==10:
                # Optional sight-line test on the unchanged armature. Keep the
                # measured, tightly tucked slide exactly as found on frame 2.
                for b in ('neck_01','neck_02','head'):
                    self.rot[b]=self.rot[b].slerp(self.rot_of('spine_04'),.70)
            # The mannequin's finger bases are kept. The preview grip controls the distal joints.
            for k in list(self.rot):
                if k.startswith(('index','pinky','middle')):del self.rot[k]
        elif f==1:
            self.spine(rz(-1),rz(1)@rx(1.5),rz(-4)@rx(6))
            for s in (1,-1):
                l=pair(s)
                self.leg(s,(.058*s,-.067 if s==1 else .03,-1),(.040*s,.04 if s==1 else .132,-1),rz(2*s))
                self.arm(s,(.298*s,.085 if s==1 else .176,-1),(.18*s,-.38 if s==1 else -.361,-1),s*4,rx(-2),s*3)
        elif f==3:
            # Wall on anatomical left. A boot plants and the far leg recovers.
            self.spine(ry(-33)@rz(9),ry(-40)@rz(-17)@rx(19),ry(-18)@rz(-4)@rx(6))
            self.leg(1,(.38,-.91,-.45),(.45,.41,-.95),ry(-76)@rx(13)@rz(-8),-20)
            self.leg(-1,(.28,.57,-1),(.42,.97,-.08),ry(-37)@rx(-55),16)
            self.arm(-1,(-.36,-1,-.27),(-.14,-.75,.82),-33,rz(2))
            self.arm(1,(.27,.91,-.68),(-.12,.42,-.91),12,rx(-4))
            self.curls={'l':.26,'r':.67}
        elif f==4:
            self.spine(rz(12)@rx(4),rz(-4)@rx(-7),rz(-4)@rx(2))
            self.leg(1,(.28,-.57,-1),(.15,.11,-1),rz(10))
            self.leg(-1,(-.22,.12,-1),(-.13,.57,-1),rz(-19)@rx(-5),-4)
            q['clavicle_l']=ry(-26)@q['spine_05']
            q['clavicle_r']=ry(26)@q['spine_05']
            self.carry(138,V((-4,-30,189)),rz(-7)@ry(-9))
        elif f==7:
            self.spine(rz(10),rz(-26)@rx(13),rz(-10)@rx(-9))
            self.leg(1,(.23,-.563,-1),(.08,.22,-1),rz(9))
            self.leg(-1,(-.15,.01,-1),(-.12,.788,-1),rz(-14)@rx(6))
            self.arm(1,(.18,-1,.41),(.18,-1,.41),35,rx(-10))
            self.arm(-1,(-.5,.82,-.82),(-.19,-.36,-1),-24)
            self.curls={'l':.14,'r':.72}
        elif f==8:
            self.spine(rz(1),rz(-5),rx(1))
            self.leg(1,(.18,-.25,-1),(.03,.08,-1),rz(1))
            self.leg(-1,(-.09,.07,-1),(-.14,.24,-1),rz(-14))
            anchor=self.at('upperarm_r')+V((-2,-26,-14))
            q['clavicle_l']=rz(-45)@q['spine_05']
            q['clavicle_r']=rz(-24)@q['spine_05']
            self.carry(100,anchor,I)
        else:
            self.curls={'l':0,'r':0}
    def finalise(self):
        self.xyz={}
        self.basis={}
        self.moves={}
        # Derive rotations relative to the original bone basis. No scale or limb translations.
        for b in bones:
            n=b.name
            base=only_rot(b.matrix_local)
            if self.weapon is None and n.startswith(('index_0','middle_0','thumb_0','ring_0','pinky_0')):
                l=n[-1]
                curl=self.curls[l]
                # The preview stores .6 in the left hand. Extend to the full curl about its fitted axes.
                g=GRIP[n]
                factor=curl/(.60 if l=='l' else 1.)
                ang=g.angle
                if ang>math.pi:ang-=math.tau
                delta=Q(g.axis,ang*factor)
                self.rot[n]=self.rot_of(b.parent.name)@base@delta@base.inverted()
            cur=self.rot_of(n)
            pr=self.rot_of(b.parent.name) if b.parent else I
            self.basis[n]=(base.inverted()@pr.inverted()@cur@base).normalized()
            self.xyz[n]=self.at(n)
            self.moves[n]=mtx(cur,(self.xyz[n]-cur@H[n])*.01)
    def key(self):
        pos,rot=self.xyz,self.basis
        for b in rig.pose.bones:
            n=b.name
            b.rotation_mode='QUATERNION'
            if n=='pelvis':
                b.location=only_rot(b.bone.matrix_local).inverted()@(pos[n]-H[n])
                b.keyframe_insert('location',frame=self.frame,group=n)
            b.rotation_quaternion=rot[n]
            b.keyframe_insert('rotation_quaternion',frame=self.frame,group=n)
    def confirm(self):
        err=max(((rig.matrix_world@b.head)*100-self.xyz[b.name]).length for b in rig.pose.bones)
        assert err<.01,(self.frame,'skeleton drift cm',err)
    def binding(self,tag):
        # Smoothly turning caps and a sliding knee bowl stand in for articulation at this stage.
        if tag in self.moves:return self.moves[tag].copy()
        kind,l=tag.rsplit('_',1)
        if kind=='tiles':
            bone='thigh_'+l
            other='calf_'+l
            neutral=self.rot_of('pelvis')@(H[other]-H[bone]).normalized()
            leg=(self.xyz[other]-self.xyz[bone]).normalized()
            bend=neutral.angle(leg)
            # Slotted suspension. The upper pair slides down instead of jamming
            # between the thigh and the lower breast when the hip closes.
            slide=min(5.22,max(0,(bend-.26)*3.78))
            return Matrix.Translation(leg*slide*.01)@self.moves[bone]
        if kind=='knee':
            bone='calf_'+l
            r=self.rot_of('thigh_'+l).slerp(self.rot_of(bone),.51)
            return mtx(r,(self.xyz[bone]-r@H[bone])*.01)
        if kind=='elbow':
            bone='lowerarm_'+l
            r=self.rot_of('upperarm_'+l).slerp(self.rot_of(bone),.42)
            return mtx(r,(self.xyz[bone]-r@H[bone])*.01)
        if kind=='cap':
            bone='upperarm_'+l
            chest=self.rot_of('spine_05')
            up=(self.xyz['lowerarm_'+l]-self.xyz[bone]).normalized()
            raise_ratio=max(0,min(1,(up.dot(chest@Z)+.60)/1.40))
            d=chest@V(((1 if l=='l' else -1)*(2.7+1.89*raise_ratio)*raise_ratio,0,2.14*raise_ratio))
            prev=(H['lowerarm_'+l]-H[bone]).normalized()
            delta=turn(chest@prev,up)
            r=I.slerp(delta,.6-.22*raise_ratio)@chest
            return mtx(r,(self.xyz[bone]+d-r@H[bone])*.01)
        raise KeyError(tag)

def prepare(scene):
    global tests
    tests=[Position(f) for f in range(1,len(POSES)+1)]
    for p in tests:p.key()
    rig.animation_data.action.name='FIT   /   ten stills, no interpolation'
    scene.frame_start=1
    scene.frame_end=len(POSES)
    for p in tests:
        scene.frame_set(p.frame)
        p.confirm()
    scene.frame_set(1)
    return tests
