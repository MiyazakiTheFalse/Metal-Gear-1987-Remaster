"""Round-trip the exported GLB in Blender 4.3, inspecting a single stride."""
import bpy
import os
from mathutils import Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.fps=30
bpy.ops.import_scene.gltf(filepath=os.path.abspath('assets/FieldStudy.glb'))
arm=next(o for o in scene.objects if o.type=='ARMATURE')
body=next(o for o in scene.objects if o.type=='MESH' and o.name.startswith('Field'))
assert len(arm.data.bones)==18
assert len(bpy.data.actions)==2
arm.animation_data.use_nla=False
arm.animation_data.action=next(a for a in bpy.data.actions if a.name.startswith("Walk"))
contact=[]
for frame in range(37):
    scene.frame_set(frame)
    foot=arm.pose.bones["FootL"].head
    if frame<=18:
        contact.append((foot.z, foot.y - .70*frame/30))
print('Stance heights, travel',contact[0],contact[-1])
assert max(abs(h-.12) for h,_ in contact)<.001
assert max(abs(y-contact[0][1]) for _,y in contact)<.001
# Freeze three samples from one imported rig into a single inspection view.
for frame,x in ((0,-1.05),(9,0),(18,1.05)):
    scene.frame_set(frame)
    graph=bpy.context.evaluated_depsgraph_get()
    ev=body.evaluated_get(graph)
    mesh=bpy.data.meshes.new_from_object(ev)
    sample=bpy.data.objects.new('Frame '+str(frame),mesh)
    scene.collection.objects.link(sample)
    sample.matrix_world=body.matrix_world.copy()
    sample.location.x+=x
body.hide_render=True
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.005))
mat=bpy.data.materials.new('Ground')
mat.diffuse_color=(.04,.061,.072,1)
bpy.context.object.data.materials.append(mat)
scene.world=bpy.data.worlds.new('Studio')
scene.world.color=(.15,.18,.23)
for pos,color,power in (((-2,-4,5),(1,.89,.75),410),((2,1,3),(.6,.86,1),500),((3,-3,2),(.68,.84,1),150)):
    bpy.ops.object.light_add(type='AREA',location=pos)
    light=bpy.context.object
    light.rotation_euler=(Vector((0,0,1))-light.location).to_track_quat('-Z','Y').to_euler()
    light.data.shape='DISK'
    light.data.size=3
    light.data.energy=power
    light.data.color=color
bpy.ops.object.camera_add(location=(3,-7,2.3))
cam=scene.camera=bpy.context.object
cam.rotation_euler=(Vector((0,0,.87))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO'
cam.data.ortho_scale=3.1
scene.render.engine='CYCLES'
scene.cycles.use_denoising=False
scene.cycles.samples=16
scene.render.resolution_x=1280
scene.render.resolution_y=820
scene.render.resolution_percentage=100
scene.render.image_settings.file_format="JPEG"
scene.render.filepath=os.path.abspath("docs/art/stride.jpg")
bpy.ops.render.render(write_still=True)
