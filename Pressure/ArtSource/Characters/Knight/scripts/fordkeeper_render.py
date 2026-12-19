"""Studio photographs from the selected, saved Fordkeeper. All output stays under Knight."""
from pathlib import Path
import sys,argparse,json
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from fordkeeper_build import *
from pose_shoot import DRAFT
from render_stage1 import pts_of
# Frame, yaw, pitch, output size, lens, framing margin, crop, orthographic height
CUTS={
  'portrait':(1,27,-4,(1728,1664),87,1.21,{'helm','brim','wrap','pauldron'},None),
  'three':(1,24,1,(1350,1920),78,1.113,None,None),
  'front':(1,0,0,(1232,1888),80,1.11,None,2.087),
  'side':(1,90,0,(1232,1888),80,1.11,None,2.087),
  'back':(1,180,0,(1232,1888),80,1.11,None,2.087),
  'silhouette':(1,0,0,(1232,1888),80,1.11,None,2.087),
  'distance':(1,0,0,(1920,1080),80,1.11,None,None),
  'helm':(1,-22,-6,(1750,1400),103,1.20,{'helm','brim'},None),
  'visor':(1,0,-4,(1728,1440),106,1.15,{'helm','brim'},None),
  'tassets':(1,27,4,(1540,1620),90,1.185,{'thigh','tasset','belt','knee'},None),
  'guard':(8,-21,3,(1512,1848),66,1.114,None,None),
  'overhead':(4,31,4,(1536,1890),60,1.119,None,None),
  'slide':(2,-57,14,(1856,1232),63,1.123,None,None),
  'wall':(3,-57,11,(1584,1728),62,1.124,None,None),
  'crouch':(5,62,8,(1584,1632),61,1.13,None,None),
  'mantle':(6,71,15,(1728,1452),60,1.12,None,None),
  'reach':(7,-62,7,(1420,1776),65,1.12,None,None),
  'lift':(10,-57,14,(1856,1232),63,1.123,None,None)}
for i,(k,label,yaw,pitch,sz) in SHOTS.items():
    CUTS[k]=(i,yaw,pitch,sz,{11:72,12:61,13:58,14:76,15:80,16:54}[i],
             {11:1.122,12:1.132,13:1.114,14:1.122,15:1.12,16:1.114}[i],None,None)
def free_studio(sc):
    for obj in [sc.camera,sc.camera.data,sc.objects['Slate cove']]+[sc.objects[n]for n,*_ in studio.LIGHTS]:
        obj.animation_data_clear()
def setup(sc,k,scale):
    fr,yaw,pitch,sz,lens,margin,section,ortho=CUTS[k]
    sz=tuple(round(v*scale)for v in sz)
    sc.frame_set(fr)
    bpy.context.view_layer.update()
    info=studio_view(sc,yaw,pitch,sz,lens,margin,section,ortho)
    # The very wide world lens sees above the normal studio wall at ten metres.
    sc.objects['Slate cove'].scale.z=1.5 if k=='distance' else 1.
    if k=='distance':
        # Pressure uses 120 degrees horizontally in third-person world projection.
        cam=sc.camera
        cam.location=V((0,-10,1.62575))
        cam.rotation_euler=rx(90).to_euler()
        cam.data.angle=math.radians(120)
        info.update(lens_mm=cam.data.lens,world_fov=120,range_m=10)
    if k=='wall':
        wall=sc.objects['Wall contact']
        wall.hide_render=False
        wall.rotation_euler=ry(-90).to_euler()
        wall.location=(float(points(sc)[:,0].max()+.0007),-3.81,0)
        wall.data.materials[0]=sc.objects['Slate cove'].data.materials[0]
    else:sc.objects['Wall contact'].hide_render=True
    if k=='silhouette':
        studio.silhouette(sc)
        sc.objects['Slate cove'].data.materials[0]=sc.objects['Seamless'].data.materials[0]
    bpy.context.view_layer.update()
    return info
def render(args):
    assert bpy.app.background
    src=Path(bpy.data.filepath).resolve()
    assert src==(SAVE if args.original else MODEL)
    sc=bpy.data.scenes[2] if args.original else bpy.context.scene
    bpy.context.window.scene=sc
    if args.original:
        assert args.views==['front']
        for o in sc.objects:
            if o.get('zone')=='existing':
                o.animation_data_clear()
                o.hide_render=o.hide_viewport=True
    studio.device(sc)
    free_studio(sc)
    sc.render.use_persistent_data=True
    dst=DRAFT if args.draft else DIR/'images'
    dst.mkdir(exist_ok=True)
    for k in sorted(args.views,key=lambda x:x=='silhouette'):
        name=('prior_' if args.original else '')+k
        out=dst/(('F_' if args.draft else '')+name+args.suffix+'.png')
        if out.exists() and args.resume:continue
        sc.cycles.samples=args.samples
        sc.cycles.adaptive_threshold=.065 if args.draft else .024
        info=setup(sc,k,args.scale)
        sc.render.filepath=str(out)
        print('FRAME',name,info,flush=True)
        bpy.ops.render.render(write_still=True,scene=sc.name)
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--views',nargs='+',default=list(CUTS))
    p.add_argument('--scale',type=float,default=1.)
    p.add_argument('--samples',type=int,default=52)
    p.add_argument('--draft',action='store_true')
    p.add_argument('--original',action='store_true')
    p.add_argument('--resume',action='store_true')
    p.add_argument('--suffix',default='')
    render(p.parse_args(sys.argv[sys.argv.index('--')+1:]if '--' in sys.argv else []))
