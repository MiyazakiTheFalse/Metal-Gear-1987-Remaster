"""Render the re-imported walk for inspection without a GLB viewer."""
import os
import tempfile
import subprocess
import bpy
from mathutils import Vector
from pathlib import Path

bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.render.fps=30
bpy.ops.import_scene.gltf(filepath=os.path.abspath("assets/FieldStudy.glb"))
arm=next(o for o in s.objects if o.type=="ARMATURE")
arm.animation_data.use_nla=False
arm.animation_data.action=next(a for a in bpy.data.actions if a.name.startswith("Walk"))
s.world=bpy.data.worlds.new("Sky")
s.world.color=(.26,.29,.32)
def surface(name,rgb):
    mat=bpy.data.materials.new(name)
    mat.diffuse_color=(*rgb,1)
    return mat
bpy.ops.mesh.primitive_plane_add(size=1200,location=(0,0,-.003))
bpy.context.object.data.materials.append(surface("Slate",(.04,.06,.071)))
paint=surface("Line",(.135,.173,.174))
for j in range(-14,15):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(0,j*.42,-.004))
    bar=bpy.context.object
    bar.scale=(12,.009,.004)
    bar.data.materials.append(paint)
for pos,rgb,power in (((-2,-4,5),(1,.87,.71),450),((2,1,3),(.59,.84,1),460),((3,-3,2),(.65,.82,1),130)):
    bpy.ops.object.light_add(type='AREA',location=pos)
    light=bpy.context.object
    light.rotation_euler=(Vector((0,0,1))-light.location).to_track_quat('-Z','Y').to_euler()
    light.data.shape='DISK'
    light.data.size=3
    light.data.energy=power
    light.data.color=rgb
    light.parent=arm
bpy.ops.object.camera_add(location=(4,-4.5,2.06))
s.camera=cam=bpy.context.object
cam.rotation_euler=(Vector((0,0,.88))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.lens=105
cam.parent=arm
s.render.engine="CYCLES"
s.cycles.samples=7
s.cycles.max_bounces=2
s.cycles.use_denoising=False
s.render.resolution_x=640
s.render.resolution_y=768
s.render.resolution_percentage=100
s.render.image_settings.file_format="PNG"
with tempfile.TemporaryDirectory() as d:
    for frame in range(36):
        s.frame_set(frame)
        arm.location.y=-frame*.70/30
        s.render.filepath=str(Path(d)/f'{frame:03}.png')
        bpy.ops.render.render(write_still=True)
    subprocess.run(['ffmpeg','-loglevel','error','-y','-framerate','30','-i',d+'/%03d.png',
                    '-vf','hqdn3d=4:3:4:3,loop=loop=2:size=36:start=0','-c:v','libx264',
                    '-crf','23','-pix_fmt','yuv420p','-movflags','+faststart','docs/art/walk.mp4'],check=True)
