"""Local Cycles studio for the Stage 1 fittings. All camera units here are metres."""
from forms import *
from math import radians as deg
from mathutils import Euler
def device(scene):
    pref=bpy.context.preferences.addons['cycles'].preferences
    try:
        available=[x[0] for x in pref.get_device_types(bpy.context)]
        for backend in ['OPTIX','CUDA','HIP','METAL','ONEAPI']:
            if backend in available:
                devices=pref.get_devices_for_type(backend)
                if any(d.type==backend for d in devices):
                    pref.compute_device_type=backend
                    for d in devices:d.use=d.type==backend
                    scene.cycles.device='GPU'
                    print('Using',backend,flush=True)
                    return
    except Exception as e:print(e)
    scene.cycles.device='CPU'

def setup(scene):
    scene.render.engine='CYCLES'
    c=scene.cycles
    c.samples=32
    c.use_denoising=True
    c.use_adaptive_sampling=True
    c.adaptive_threshold=.032
    c.max_bounces=5
    c.diffuse_bounces=2
    c.glossy_bounces=3
    c.transparent_max_bounces=3
    c.sample_clamp_indirect=3
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.22
    scene.render.film_transparent=False
    scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGB'
    scene.render.image_settings.color_depth='8'
    scene.render.image_settings.compression=28
    scene.render.filepath='//renders/'
    scene.render.use_file_extension=True
    scene.render.fps=1
    scene.frame_start=1
    scene.frame_end=len(rigref.POSES)
    for i,k in enumerate(rigref.POSES,1):scene.timeline_markers.new(k,frame=i)
    scene.world=bpy.data.worlds.new('Pearl / '+scene.name)
    scene.world.use_nodes=True
    bg=next(n for n in scene.world.node_tree.nodes if n.type=='BACKGROUND')
    bg.inputs[0].default_value=(.242,.259,.295,1)
    bg.inputs[1].default_value=.32
    scene.unit_settings.system='METRIC'
    scene.unit_settings.length_unit='CENTIMETERS'
    scene.unit_settings.scale_length=1
    scene.frame_set(1)

def make_light(c,label,size,energy,color):
    datab=bpy.data.lights.new(label,'AREA')
    datab.energy=energy
    datab.shape='RECTANGLE'
    datab.size=size[0]
    datab.size_y=size[1]
    datab.color=color
    ob=bpy.data.objects.new(label,datab)
    c.objects.link(ob)
    return ob
def blankwall(name,flat=False):
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    n=mat.node_tree.nodes
    n.clear()
    add=n.new
    link=mat.node_tree.links.new
    def new(k,x,y):
        node=add(k)
        node.location=(x,y)
        return node
    output=new('ShaderNodeOutputMaterial',550,0)
    emit=new('ShaderNodeEmission',330,0)
    link(emit.outputs[0],output.inputs[0])
    emit.inputs[1].default_value=1
    if flat:
        emit.inputs[0].default_value=(1,1,1,1)
        return mat
    coord=new('ShaderNodeTexCoord',-960,140)
    delta=new('ShaderNodeVectorMath',-744,140)
    delta.operation='SUBTRACT'
    delta.inputs[1].default_value=(.48,.55,0)
    link(coord.outputs['Window'],delta.inputs[0])
    dist=new('ShaderNodeVectorMath',-532,140)
    dist.operation='LENGTH'
    link(delta.outputs[0],dist.inputs[0])
    ramp=new('ShaderNodeValToRGB',-317,200)
    ramp.color_ramp.elements[0].color=(.481,.463,.436,1)
    ramp.color_ramp.elements[1].position=.73
    ramp.color_ramp.elements[1].color=(.193,.19,.187,1)
    link(dist.outputs[1],ramp.inputs[0])
    ao=new('ShaderNodeAmbientOcclusion',-319,-159)
    ao.inputs['Distance'].default_value=.57
    ao.samples=6
    node=new('ShaderNodeMixRGB',81,55)
    node.blend_type='MULTIPLY'
    node.inputs[0].default_value=1.
    link(ramp.outputs[0],node.inputs[1])
    link(ao.outputs[0],node.inputs[2])
    link(node.outputs[0],emit.inputs[0])
    return mat
def plane(c,name,mat,size=42):
    obj=bpy.data.objects.new(name,bpy.data.meshes.new(name))
    obj.data.from_pydata([(-size,-size,0),(size,-size,0),(size,size,0),(-size,size,0)],[],[(0,1,2,3)])
    obj.data.materials.append(mat)
    obj.visible_diffuse=False
    obj.visible_glossy=False
    obj.visible_transmission=False
    obj.visible_shadow=False
    obj.visible_volume_scatter=False
    obj.display_type='WIRE'
    c.objects.link(obj)
    return obj
# Key, fill and back rims are bound to the viewing direction for consistent material comparison.
LIGHTS=[
    ('Softbox / old ivory',(-2.17,-2.36,2.24),(1.89,2.27),469,(1,.932,.843)),
    ('Strip / west',(1.97,-1.11,.81),(.56,2.11),121,(.765,.871,1)),
    ('Rim / steel',(.83,1.72,1.52),(.84,2.48),527,(.725,.855,1)),
    ('Rim / russet',(-1.92,1.13,.18),(.72,1.71),193,(1,.795,.612)),
    ('Veil',(0,-3.1,.33),(2.71,2.12),67,(.949,.931,.93)),
    ('Top',(-.34,.17,2.91),(1.33,1.12),122,(1,.939,.886))]
def photographic(scene):
    c=col('90  /  Neutral studio',scene.collection)
    mat=blankwall('Studio   /   chalk')
    blank=blankwall('Studio   /   white',True)
    base=plane(c,'Ground',mat)
    back=plane(c,'Seamless',mat)
    wallmat=blankwall('Studio   /   slate')
    ramp=next(n for n in wallmat.node_tree.nodes if n.type=='VALTORGB').color_ramp
    ramp.elements[0].color=(.315,.311,.306,1)
    ramp.elements[1].color=(.135,.138,.145,1)
    wall=plane(c,'Wall contact',wallmat,4)
    wall.hide_render=True
    for name,_,size,pow,colr in LIGHTS:make_light(c,name,size,pow,colr)
    cam=bpy.data.objects.new('Survey',bpy.data.cameras.new('Survey'))
    c.objects.link(cam)
    cam.data.clip_start=.02
    cam.data.clip_end=60
    cam.data.passepartout_alpha=1
    scene.camera=cam
    return c

def camera(sc,yaw,pitch,at,span,size,perspective=False,scale=1,background=True):
    cam=sc.camera
    sc.render.resolution_x,sc.render.resolution_y=size
    R=rz(yaw)
    dr=R@rx(-pitch)@(-Y)
    target=V(at)
    cam.rotation_euler=(-dr).to_track_quat('-Z','Y').to_euler()
    cam.location=target+dr*(span if perspective else 6)
    cam.data.type='PERSP' if perspective else 'ORTHO'
    cam.data.sensor_fit='HORIZONTAL' if perspective else 'AUTO'
    if perspective:
        cam.data.angle=deg(120)
    else:cam.data.ortho_scale=span
    sc.objects['Seamless'].location=target-3*dr
    sc.objects['Seamless'].rotation_euler=dr.to_track_quat('Z','Y').to_euler()
    sc.objects['Ground'].hide_render=not background
    for name,loc,sz,pow,colr in LIGHTS:
        ob=sc.objects[name]
        aim=V((0,0,1.14))
        ob.location=aim+R@V(loc)*scale
        ob.rotation_euler=(aim-ob.location).to_track_quat('-Z','Y').to_euler()
        ob.data.energy=pow*scale*scale*.33
        ob.data.size=sz[0]*scale
        ob.data.size_y=sz[1]*scale
    bpy.context.view_layer.update()
def silhouette(sc):
    black=bpy.data.materials.get('Studio   /   cut paper')
    if black is None:
        black=bpy.data.materials.new('Studio   /   cut paper')
        black.use_nodes=True
        n=black.node_tree.nodes
        emission=n.new('ShaderNodeEmission')
        emission.inputs[0].default_value=(0,0,0,1)
        black.node_tree.links.new(emission.outputs[0],next(v for v in n if v.type=='OUTPUT_MATERIAL').inputs[0])
    for ob in sc.objects:
        if ob.type=='MESH' and 'fit' in ob:
            for k in ob.material_slots:
                k.link='OBJECT'
                k.material=black
    sc.objects['Seamless'].data.materials[0]=bpy.data.materials.get('Studio   /   white') or blankwall('Studio   /   white',True)
    sc.objects['Ground'].hide_render=True
    sc.view_settings.view_transform='Standard'
    sc.view_settings.look='None'
    sc.view_settings.exposure=0.
    sc.cycles.use_denoising=False
    sc.cycles.samples=8
