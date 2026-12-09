"""Renders a first-person-ish preview of an inspect clip on the real mannequin mesh.
  blender -b --factory-startup --python render_preview.py -- <Left|Right> <frame> <out.png>"""
import os, sys
import bpy
from mathutils import Vector
side, frame, out, view = (sys.argv[sys.argv.index("--") + 1:] + ["shoulder"])[:4]
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, "A_Inspect_%sHand.fbx" % side), use_anim=True, ignore_leaf_bones=False)
clip_arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
action = clip_arm.animation_data.action
bpy.ops.import_scene.fbx(filepath=os.path.join(ROOT, "Mannequin", "SKM_Manny_Simple.fbx"), ignore_leaf_bones=False)
arm = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE" and o is not clip_arm)
arm.animation_data_create()
arm.animation_data.action = action
if hasattr(arm.animation_data, "action_slot") and action.slots:
    arm.animation_data.action_slot = action.slots[0]
bpy.data.objects.remove(clip_arm)
scene = bpy.context.scene
scene.frame_set(int(frame))
bpy.context.view_layer.update()
w = arm.matrix_world
pb = arm.pose.bones
head = w @ pb["head"].head
right = (w @ pb["upperarm_r"].head - w @ pb["upperarm_l"].head); right.z = 0; right.normalize()
fwd = Vector((0, 0, 1)).cross(right).normalized()
cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); scene.collection.objects.link(cam)
cam.location = (head - fwd * 0.55 + right * 0.25 + Vector((0, 0, 0.25))) if view == "shoulder" else (head + fwd * 2.2 - right * 0.6 - Vector((0, 0, 0.3)))
look = (head + fwd * 0.4 - Vector((0, 0, 0.2))) if view == "shoulder" else (head - Vector((0, 0, 0.5)))
cam.rotation_euler = (look - cam.location).to_track_quat("-Z", "Y").to_euler()
cam.data.lens = 28
scene.camera = cam
scene.render.engine = "BLENDER_WORKBENCH"
scene.display.shading.light = "STUDIO"
scene.render.resolution_x, scene.render.resolution_y = 960, 540
scene.render.filepath = out
bpy.ops.render.render(write_still=True)
