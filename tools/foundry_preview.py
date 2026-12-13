"""Run from repository root with blender -b -t 8 -P tools/foundry_preview.py."""
import bpy, bmesh, math, os, subprocess, tempfile
from mathutils import Vector, Euler
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=48
scene.cycles.use_denoising=False
scene.render.resolution_x=1280
scene.render.resolution_y=720
scene.render.resolution_percentage=100
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=1
mats={}
batch=bmesh.new()
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['g++','-std=c++17','tools/foundry_preview.cpp','-o',d+'/scene'],check=True)
    lines=subprocess.check_output([d+'/scene']+[os.getenv('POSE','pair')],text=True)
for line in lines.splitlines():
    kind,col,*values=line.split()
    color=[(v/255)**2.2 for v in bytes.fromhex(col)]
    x,y,z,*args=map(float,values)
    loc=Vector((x,-y,z))/100
    if kind=='L':
        power,radius,shadow=args
        light=bpy.data.lights.new('Practical','POINT')
        light.energy=power/10
        light.color=color
        light.shadow_soft_size=.34
        obj=bpy.data.objects.new('Practical',light)
        scene.collection.objects.link(obj)
        obj.location=loc
        continue
    if col not in mats:
        mat=bpy.data.materials.new(col)
        mat.diffuse_color=(*color,1)
        mat.use_nodes=True
        shader=mat.node_tree.nodes.get('Principled BSDF')
        shader.inputs['Base Color'].default_value=(*color,1)
        shader.inputs['Roughness'].default_value=.76 if col in ("485849","ae4223","94937a","292322","356da0","344638","1e3952") else .53
        if col=='eaffff':
            shader.inputs['Emission Color'].default_value=(*color,1)
            shader.inputs['Emission Strength'].default_value=4
        mats[col]=mat
    if kind=='M':
        nums=list(map(float,values))
        vv=[batch.verts.new(((nums[i]-950)/100,-nums[i+1]/100,(nums[i+2]-11)/100)) for i in range(0,len(nums),3)]
        def face(vertices,smooth=False):
            f=batch.faces.new(vertices)
            f.material_index=list(mats).index(col)
            f.smooth=smooth
        for i in range(len(vv)-24):
            j=i+1 if i%24!=23 else i-23
            face([vv[i],vv[i+24],vv[j+24],vv[j]],True)
        face(vv[:24])
        face(vv[-24:][::-1])
        continue
    a,b,c,p,r,h=args
    rot=Euler(tuple(math.radians(v) for v in (r,-p,-h))).to_matrix()
    verts=bmesh.ops.create_cube(batch,size=1)['verts']
    for v in verts:
        v.co=loc+rot @ Vector((v.co.x*a,v.co.y*b,v.co.z*c))/100
        for face in v.link_faces:
            face.material_index=list(mats).index(col)
mesh=bpy.data.meshes.new('Hall')
for mat in mats.values(): mesh.materials.append(mat)
batch.to_mesh(mesh)
obj=bpy.data.objects.new('Hall',mesh)
scene.collection.objects.link(obj)
bevel=obj.modifiers.new('Preview edge highlights','BEVEL')
bevel.width=.009
bevel.segments=2
bpy.ops.object.camera_add(location=(-12.05,-.82,.73))
cam=scene.camera=bpy.context.object
cam.rotation_euler=(Vector((-3,0,.38))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.lens=20
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.quality=93
os.makedirs('docs/art',exist_ok=True)
mode=os.getenv('POSE','pair')
pair=mode=='pair'
if pair:
    cam.location=(-6.37,-.73,1.03)
    cam.rotation_euler=(Vector((-9.43,0,.29))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=49
if mode=='equipped':
    cam.location=(-7.1,-1.86,1.02)
    cam.rotation_euler=(Vector((-9.5,0,.34))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=56
name={'pair':'pair','seized':'hall','equipped':'suit'}[mode]
scene.render.filepath=os.path.abspath('docs/art/'+name+'.jpg')
bpy.ops.render.render(write_still=True)
