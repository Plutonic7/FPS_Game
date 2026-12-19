"""Lay out rendered stills as native Blender image planes for two printable review sheets."""
from pathlib import Path
import bpy,sys,math,os,struct
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from forms import lin
from poses import K
P,F=K/'Pose_Studies',K/'Fordkeeper'
BLACK='101718'
CREAM='E7E5DB'
MINT='A3C6BB'
BRASS='D2AF7F'
MUTED='AFBAB6'
RULE='40534F'
class Sheet:
    def __init__(self,width,height,path):
        assert bpy.app.background and not bpy.data.filepath
        bpy.ops.wm.read_factory_settings(use_empty=True)
        self.path=path
        self.W,self.H=width,height
        self.sc=sc=bpy.context.scene
        sc.render.engine='CYCLES'
        sc.cycles.device='CPU'
        sc.render.threads_mode='FIXED'
        sc.render.threads=6
        sc.cycles.samples=32
        sc.cycles.use_denoising=False
        sc.cycles.use_adaptive_sampling=False
        sc.cycles.max_bounces=0
        sc.view_settings.view_transform='Standard'
        sc.view_settings.look='None'
        sc.render.resolution_x=width
        sc.render.resolution_y=height
        sc.render.resolution_percentage=100
        sc.render.image_settings.file_format='PNG'
        sc.render.image_settings.color_mode='RGB'
        sc.render.image_settings.compression=28
        sc.world=bpy.data.worlds.new('Ink')
        sc.world.color=lin(BLACK)[:3]
        cam=bpy.data.cameras.new('Sheet')
        cam.type='ORTHO'
        cam.ortho_scale=max(width,height)*.001
        o=bpy.data.objects.new('Stand',cam)
        sc.collection.objects.link(o)
        o.location=(0,0,4.2)
        sc.camera=o
        self.materials={}
        root=Path(os.environ.get('WINDIR','C:/Windows'))/'Fonts'
        self.fonts={k:bpy.data.fonts.load(str(root/(k+'.ttf')))for k in ('georgia','georgiai','segoeui','consola','consolab')}
    def mat(self,c):
        if c in self.materials:return self.materials[c]
        m=bpy.data.materials.new(str(c))
        m.use_nodes=True
        nodes=m.node_tree.nodes
        nodes.clear()
        out=nodes.new('ShaderNodeOutputMaterial')
        emit=nodes.new('ShaderNodeEmission')
        links=m.node_tree.links
        links.new(emit.outputs[0],out.inputs[0])
        if isinstance(c,Path):
            tex=nodes.new('ShaderNodeTexImage')
            tex.image=bpy.data.images.load(str(c),check_existing=True)
            tex.extension='EXTEND'
            tex.interpolation='Linear'
            coords=nodes.new('ShaderNodeTexCoord')
            links.new(coords.outputs['Generated'],tex.inputs[0])
            links.new(tex.outputs[0],emit.inputs[0])
        else:emit.inputs[0].default_value=lin(c)
        self.materials[c]=m
        return m
    def pos(self,x,y,z=0):return (.001*(x-.5*self.W),.001*(.5*self.H-y),z)
    def rect(self,x,y,w,h,c,z=.003):
        mesh=bpy.data.meshes.new('Frame')
        mesh.from_pydata([self.pos(x,y+h,z),self.pos(x+w,y+h,z),self.pos(x+w,y,z),self.pos(x,y,z)],[],[(0,1,2,3)])
        mesh.materials.append(self.mat(c))
        self.sc.collection.objects.link(bpy.data.objects.new('Frame',mesh))
    def title(self,x,y,s,size,color=CREAM,face='georgia',align='LEFT'):
        font=bpy.data.curves.new('Label','FONT')
        font.font=self.fonts[face]
        font.body=s
        font.align_x=align
        font.align_y='BOTTOM_BASELINE'
        font.resolution_u=8
        font.size=.001*size
        font.materials.append(self.mat(color))
        ob=bpy.data.objects.new(s,font)
        ob.location=self.pos(x,y,.009)
        self.sc.collection.objects.link(ob)
    def photo(self,base,id,x,y,w):
        path=base/'images'/(id+'.png')
        with path.open('rb')as f:raw=f.read(24)
        nx,ny=struct.unpack('>II',raw[16:24])
        h=round(w*ny/nx)
        self.rect(x,y,w,h,path)
        return h
    def render(self):
        self.rect(-3,-3,self.W+6,self.H+6,BLACK,0.)
        if '--proof' in sys.argv:
            self.sc.render.resolution_percentage=34
            self.sc.cycles.samples=12
            self.sc.render.filepath=str(K/'_pose_work'/(self.path.parent.name+'_sheet.png'))
        else:self.sc.render.filepath=str(self.path)
        bpy.ops.render.render(write_still=True,scene=self.sc.name)
def original():
    data=[('vigil','Vigil'),('sprint','Full tilt'),('crosscut','Crosscut'),('watch','Rear watch'),('oath','The oath'),('kick','Flying kick')]
    W=1696
    col=512
    gutter=16
    pad=64
    H=345
    for key,_ in data:
        with (P/'images'/('A_'+key+'.png')).open('rb')as f:w,h=struct.unpack('>II',f.read(24)[16:24])
        H+=round(col*h/w)+82
    s=Sheet(W,H,P/'overview.png')
    s.title(pad,59,'PRESSURE    /    CHARACTER ART',29,BRASS,'consola')
    s.title(W-pad,59,'01   —   ORIGINAL STUDIES',29,BRASS,'consola','RIGHT')
    s.title(pad,150,'Six poses, three knights',99)
    s.rect(pad,186,W-2*pad,2,RULE)
    for i,name in enumerate(('A   The Bell Warden','B   The Fordkeeper','C   The Last Witness')):
        s.title(pad+(col+gutter)*i,240,name,41,MINT)
    y=256
    for j,(key,name)in enumerate(data):
        s.title(pad,y+53,str(j+11)+'   /   '+name.upper(),31,BRASS,'consola')
        y+=68
        for i,a in enumerate('ABC'):height=s.photo(P,a+'_'+key,pad+(col+gutter)*i,y,col)
        y+=height+14
    s.title(pad,H-34,'STAGE 01    /    BLENDER 5.3.1      •      ORIGINAL MANNEQUIN      •      COMPARISON POSES',24,MUTED,'consola')
    s.render()
def selected():
    s=Sheet(2140,1228,F/'overview.png')
    s.title(58,60,'PRESSURE   /   SELECTED CHARACTER',29,BRASS,'consola')
    s.title(58,152,'The Fordkeeper',103)
    s.title(2082,62,'B.02    /    ARMOUR STUDY',28,MINT,'consola','RIGHT')
    s.title(2082,144,'Bell Warden visor and thigh plates',40,CREAM,'georgiai','RIGHT')
    s.rect(58,189,2024,2,RULE)
    y=218
    height=900
    left=round(height*1728/1664)
    mid=round(height*1350/1920)
    right=2024-left-mid-32
    x=58
    s.photo(F,'portrait',x,y,left)
    s.title(x,y+height+55,'01    /    RAIN BRIM  +  FOLDED VISOR',27,BRASS,'consola')
    x+=left+16
    s.photo(F,'three',x,y,mid)
    s.title(x,y+height+55,'02    /    FULL FIGURE',27,BRASS,'consola')
    x+=mid+16
    h0=s.photo(F,'tassets',x,y,right)
    h1=s.photo(F,'visor',x,y+h0+16,right)
    y2=y+h0+16+h1
    s.rect(x,y2+24,right,2,RULE)
    s.title(x,y2+75,'Three plates per thigh',34,CREAM)
    s.title(x,y+height+55,'03   /   PLATES AND BRIM',27,BRASS,'consola')
    s.render()
if __name__=='__main__':
    if '--poses' in sys.argv:original()
    if '--fordkeeper' in sys.argv:selected()
