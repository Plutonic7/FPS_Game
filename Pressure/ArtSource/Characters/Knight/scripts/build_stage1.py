"""Run with Blender 5.3.1 -b --factory-startup --disable-autoexec --python-exit-code 1 -P scripts/build_stage1.py
The script requires a factory file. No project sources are ever saved over."""
import os,sys,time
from pathlib import Path
import bpy
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
from forms import *
import studio,helms,harness,cuirass,mantles
from poses import K,ART
names={'A':'The Bell Warden','B':'The Fordkeeper','C':'The Last Witness'}
def figure(s,id):
    d=Design(s,id,names[id])
    cuirass.foundation(d)
    cuirass.breast(d)
    mantles.throat(d)
    mantles.pennants(d)
    helms.helm(d)
    for sign in (1,-1):
        harness.legs(d,sign)
        harness.arm(d,sign)
        mantles.shoulder(d,sign)
    print('Constructed',id,len(d.collection.all_objects),'parts',flush=True)
    return d

def gear(scene,tests):
    colref=col('80  /  Existing equipment • fit only',scene.collection)
    for item in ['Greatsword','ShotoSheath','SM_Grapple_L3']:
        grab=item.startswith('SM_')
        file=ART/'Weapons/Grapple/Grapple.blend' if grab else ART/'Styled/AshenForge'/item/(item+'.blend')
        with bpy.data.libraries.load(str(file),link=False) as (src,dst):
            dst.objects=[item]
        o=dst.objects[0]
        colref.objects.link(o)
        bpy.context.view_layer.update()
        if not grab:o.data.transform(o.matrix_world.copy())
        o.matrix_world=Matrix.Identity(4)
        o.name='FIT  /  '+item
        o['source']=str(file.relative_to(ART))
        o['zone']='existing'
        o.rotation_mode='QUATERNION'
        o.hide_render=True
        o.display_type='WIRE'
        if not grab:
            # Existing props are reference gauges. Mute luminous slots in the comparison.
            for k in o.material_slots:
                original=k.name
                k.link='OBJECT'
                k.material=next((M[target] for key,target in [('Iron','blue'),('Edge','silver'),('Grip','hide'),('Copper','darkgold'),('Ember','darkgold'),('Rune','gold')] if key in original),M['deep'])
        for p in tests:
            if grab:
                orient=rigref.from_engine(rigref.source['rest']['lowerarm_l'])
                start=rigref.H['lowerarm_l']+orient@X*12
                mat=p.moves['lowerarm_l']@mtx(orient@rx(90),start*.01)
            elif item=='ShotoSheath':
                mat=p.moves['spine_02']@mtx(ry(math.degrees(math.atan(.15))),V((-.28,.15,1.04)))
            else:
                mat=p.weapon if p.weapon is not None else Matrix.Translation((0,0,-4))
            o.matrix_basis=mat
            for key in ('rotation_quaternion','location'):o.keyframe_insert(key,frame=p.frame,group=item)
        o.animation_data.action.name='Existing reference / '+item
    return colref

def hide(scene,cols):
    v=scene.view_layers[0]
    for c in cols:
        for obj in c.all_objects:
            if obj.name in v.objects:obj.hide_set(True,view_layer=v)
def layout(s):
    for ws in bpy.data.screens:
        for area in ws.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.overlay.show_overlays=False
                space.shading.type='SOLID'
                space.shading.color_type='MATERIAL'
                space.shading.light='STUDIO'
                space.shading.show_cavity=True
                space.shading.cavity_type='BOTH'
                space.shading.curvature_ridge_factor=1.32
                space.shading.curvature_valley_factor=1.31
                space.shading.show_specular_highlight=True
                space.shading.background_type='VIEWPORT'
                space.shading.background_color=(.25,.245,.24)
                space.region_3d.view_rotation=(rz(9)@rx(87)).normalized()
                space.region_3d.view_distance=3.47
                space.region_3d.view_location=(0,0,.92)
                space.region_3d.view_perspective='ORTHO'
                space.clip_start=.01

def assemble():
    assert bpy.app.background and not bpy.data.filepath,'Run only in a fresh background Blender.'
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version=0
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    s=bpy.context.scene
    s.name='00   •   Compare'
    controls=rigref.load_reference(s)
    tests=rigref.prepare(s)
    swatches()
    make_drivers(controls,tests)
    refs=gear(s,tests)
    stage=studio.photographic(s)
    designs=[figure(s,key) for key in names]
    studio.setup(s)
    identity={}
    for i,d in enumerate(designs):
        sc=bpy.data.scenes.new('0%d   •   %s'%(i+1,d.name))
        bpy.context.window.scene=sc
        for c in [controls,stage,refs,d.collection]:sc.collection.children.link(c)
        lens=s.camera.copy()
        lens.data=s.camera.data.copy()
        lens.name='Survey  /  '+d.id
        sc.collection.objects.link(lens)
        sc.camera=lens
        sc['letter']=d.id
        studio.setup(sc)
        studio.camera(sc,28,4,(0,0,.925),2.01,(1050,1550))
        hide(sc,[controls,stage,refs])
        lens.hide_set(True,view_layer=sc.view_layers[0])
        s.collection.children.unlink(d.collection)
        pivot=bpy.data.objects.new('Study '+d.id+'  /  '+d.name,None)
        pivot.instance_type='COLLECTION'
        pivot.instance_collection=d.collection
        pivot.empty_display_size=.085
        for frame,spread in enumerate((.98,1.84,1.57,1.47,1.37,1.38,1.42,1.23,1.48,1.84),1):
            pivot.location.x=spread*(i-1)
            pivot.keyframe_insert('location',frame=frame)
        pivot.rotation_euler.z=radval(-14)
        s.collection.objects.link(pivot)
        identity[d.id]=sc.name
    bpy.context.window.scene=s
    hide(s,[controls,stage,refs])
    for a in bpy.data.actions:
        for layer in a.layers:
            for strip in layer.strips:
                for ch in strip.channelbags:
                    for curve in ch.fcurves:
                        for k in curve.keyframe_points:k.interpolation='CONSTANT'
    for sc in bpy.data.scenes:sc.frame_set(1)
    studio.camera(s,0,2,(0,-.01,.926),3.04,(2400,1680),scale=1.37)
    layout(s)
    note=bpy.data.texts.new('START HERE • PRESSURE')
    note.write("""PRESSURE     /     KNIGHT     •     STAGE 01
Three directions, one measured 88-bone mannequin. No final skinning or game import.
Use the Scene selector at the top of Blender for Compare or an individual fitting.
Use the left/right arrows for discrete poses. Frame 9 is the original bind position.
1  At ease     2  Slide     3  Wall run     4  Overhead      5  Crouch
6  Mantle      7  Grapple   8  Shoulder guard               9  Bind
10 Slide lift is a proposed neck adjustment. Frame 2 preserves the source slide.
In an individual scene, enable overlays and use the eye in collection 00 to reveal
the wire mannequin and the original armature. In 80, the sword gauge is placed
only on 4 & 8. The scabbard and grapple are separate existing equipment gauges.
These reference objects start hidden. Collections 05 / 06 are the two gauntlets.
10 isolates short cloth. L and R always refer to the knight's own side.
The comparison scene uses instances. Edit a piece in its own scene.
See REVIEW.html and README.md beside this file for clipping and the design notes.
""")
    s.frame_set(1)
    bpy.context.view_layer.update()
    bpy.data.orphans_purge(do_recursive=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(K/'Pressure_Knight_Stage1.blend'),compress=True,relative_remap=False)
if __name__=='__main__':assemble()
