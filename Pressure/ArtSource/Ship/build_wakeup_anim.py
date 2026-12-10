"""
Builds A_WakeUp (ship hub intro) on the UE mannequin skeleton: lying on the bed, sitting up,
swinging the legs over the side, standing. 6 s at 30 fps, ending on MM_Idle's first frame.

  blender -b --factory-startup --python Pressure/ArtSource/Ship/build_wakeup_anim.py

Positions are measured from the standing spot (the root): f = the way you face once standing,
so the bed is behind you (f -0.2 .. -1.2 m, 0.5 m high, long side across).
"""
import math
import os

import bpy
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
IDLE = os.path.join(HERE, "..", "Animations", "Mannequin", "MM_Idle.fbx")
FPS, END = 30, 180

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.fps = FPS
bpy.ops.import_scene.fbx(filepath=IDLE, use_anim=True, ignore_leaf_bones=False, automatic_bone_orientation=False)
arm = next(o for o in scene.objects if o.type == "ARMATURE")
action = arm.animation_data.action if arm.animation_data else None
scene.frame_set(0 if action is None else int(action.frame_range[0]))
base = {pb.name: pb.matrix_basis.copy() for pb in arm.pose.bones}
if arm.animation_data:
    arm.animation_data.action = None
for pb in arm.pose.bones:
    pb.rotation_mode = "QUATERNION"
    pb.matrix_basis = base[pb.name]
bpy.context.view_layer.update()
for o in [o for o in scene.objects if o is not arm and o.type == "MESH"]:
    bpy.data.objects.remove(o)

w = arm.matrix_world.copy()
w3 = w.to_3x3().normalized()
pose = arm.pose.bones
up = Vector((0, 0, 1))
forward = (w @ pose["ball_l"].head) - (w @ pose["foot_l"].head)
forward.z = 0
forward.normalize()
right = forward.cross(up).normalized()

pelvis_idle = pose["pelvis"].matrix.copy()
foot_idle = {s: pose["foot_" + s].matrix.to_quaternion() for s in "lr"}
pelvis_world = w @ pose["pelvis"].head
origin = Vector((pelvis_world.x, pelvis_world.y, 0))


def at(f, r, u):
    return origin + forward * f + right * r + up * u


def rotate_about_head(name, rot_world):
    bone = pose[name]
    rot = (w3.inverted() @ rot_world @ w3).to_4x4()
    pivot = bone.matrix.to_translation()
    bone.matrix = Matrix.Translation(pivot) @ rot @ Matrix.Translation(-pivot) @ bone.matrix
    bpy.context.view_layer.update()


def aim(name, child, target):
    pivot = w @ pose[name].head
    q = ((w @ pose[child].head) - pivot).rotation_difference(target - pivot)
    rotate_about_head(name, q.to_matrix())


def two_bone(upper, lower, end, target, pole):
    start = w @ pose[upper].head
    a_len = ((w @ pose[lower].head) - start).length
    b_len = ((w @ pose[end].head) - (w @ pose[lower].head)).length
    to_t = target - start
    d = min(to_t.length, (a_len + b_len) * 0.999)
    direction = to_t.normalized()
    a = (a_len ** 2 - b_len ** 2 + d ** 2) / (2 * d)
    h = math.sqrt(max(0.0, a_len ** 2 - a ** 2))
    perp = (pole - direction * pole.dot(direction)).normalized()
    aim(upper, lower, start + direction * a + perp * h)
    aim(lower, end, start + direction * d)


def basis(f, u):
    f = f.normalized()
    u = (u - f * u.dot(f)).normalized()
    return Matrix((f, u, f.cross(u))).transposed()


def body(pelvis_pos, face, spine):
    """Moves and turns the whole body: the chest faces `face`, the spine runs along `spine`."""
    for pb in pose:
        pb.matrix_basis = base[pb.name]
    bpy.context.view_layer.update()
    rot = basis(face, spine) @ basis(forward, up).inverted()
    rot_arm = (w3.inverted() @ rot @ w3).to_4x4()
    pivot = pelvis_idle.to_translation()
    new_pos = w.inverted() @ pelvis_pos
    pose["pelvis"].matrix = Matrix.Translation(new_pos) @ rot_arm @ Matrix.Translation(-pivot) @ pelvis_idle
    bpy.context.view_layer.update()


def legs(targets, flat=True):
    for s, target in zip("lr", targets):
        two_bone("thigh_" + s, "calf_" + s, "foot_" + s, target, (forward + up * 0.6).normalized())
        if flat:
            foot = pose["foot_" + s]
            pos = foot.matrix.to_translation()
            foot.matrix = Matrix.Translation(pos) @ foot_idle[s].to_matrix().to_4x4()
            bpy.context.view_layer.update()


def key(frame):
    for pb in pose:
        pb.keyframe_insert("location", frame=frame)
        pb.keyframe_insert("rotation_quaternion", frame=frame)
        pb.keyframe_insert("scale", frame=frame)


head_left = -right  # lying with your head to your left (toward the camera)

for frame in (0, 40):  # asleep on your back
    body(at(-0.70, 0.12, 0.62), up, head_left)
    key(frame)
body(at(-0.70, 0.12, 0.63), (up + forward * 0.25).normalized(), (head_left + up * 0.08).normalized())  # stirring
key(55)
body(at(-0.55, 0.06, 0.64), (up + forward).normalized(), (head_left + up).normalized())               # propped up
legs((at(-0.15, 0.25, 0.60), at(-0.15, 0.45, 0.60)), flat=False)
key(80)
for frame in (108, 122):  # sitting on the edge of the bed
    body(at(-0.30, 0.0, 0.64), forward, up)
    legs((at(0.10, -0.13, 0.09), at(0.10, 0.13, 0.09)))
    key(frame)
body(at(-0.22, 0.0, 0.66), (forward - up * 0.5).normalized(), (up + forward * 0.5).normalized())       # lean to rise
legs((at(0.06, -0.13, 0.09), at(0.06, 0.13, 0.09)))
key(138)
for frame in (165, END):  # standing: the idle pose
    for pb in pose:
        pb.matrix_basis = base[pb.name]
    bpy.context.view_layer.update()
    key(frame)


act = arm.animation_data.action
act.name = "A_WakeUp"
scene.frame_start, scene.frame_end = 0, END
bpy.ops.object.select_all(action="DESELECT")
arm.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.fbx(filepath=os.path.join(HERE, "A_WakeUp.fbx"), use_selection=True, object_types={"ARMATURE"},
                         add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False,
                         bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
                         bake_anim_simplify_factor=0.0, armature_nodetype="NULL",
                         primary_bone_axis="Y", secondary_bone_axis="X")
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "A_WakeUp.blend"))
print("BUILT A_WakeUp")
