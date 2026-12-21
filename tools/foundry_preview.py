"""Run from repository root with blender -b -t 8 -P tools/foundry_preview.py."""
import bpy, bmesh, math, os, subprocess, tempfile
from mathutils import Vector, Euler
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.samples=int(os.getenv('SAMPLES','48'))
scene.cycles.use_denoising=False
scene.render.resolution_x=1280
scene.render.resolution_y=720
scene.render.resolution_percentage=int(os.getenv('SCALE','100'))
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=1
mats={}
batch=bmesh.new()
paint=batch.verts.layers.float_color.new("Pigment")
# Model loops carry the same colour and roughness data as the Unreal mesh.
cloth=bpy.data.materials.new("Surface")
cloth.use_nodes=True
node=cloth.node_tree.nodes.new("ShaderNodeVertexColor")
node.layer_name="Pigment"
bsdf=cloth.node_tree.nodes.get("Principled BSDF")
cloth.node_tree.links.new(node.outputs["Color"],bsdf.inputs["Base Color"])
cloth.node_tree.links.new(node.outputs["Alpha"],bsdf.inputs["Roughness"])
mats["surface"]=cloth
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['g++','-std=c++17','tools/foundry_preview.cpp','-o',d+'/scene'],check=True)
    lines=subprocess.check_output([d+'/scene']+[os.getenv('POSE','pair')],text=True)
for line in lines.splitlines():
    if line.startswith("C "):
        values=list(map(float,line.split()[1:]))
        assert len(values)==4*len(vv)
        for i,vertex in enumerate(vv):
            vertex[paint]=values[4*i:4*i+4]
        continue
    kind,col,*values=line.split()
    color=[(v/255)**2.2 for v in bytes.fromhex(col)]
    x,y,z,*args=map(float,values[:3] if kind=="I" else values)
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
    if kind=='I':
        i=values.index('|')
        nums=list(map(float,values[:i]))
        indices=list(map(int,values[i+1:]))
        vv=[batch.verts.new(((nums[j]-950)/100,-nums[j+1]/100,(nums[j+2]-11)/100)) for j in range(0,len(nums),3)]
        for j in range(0,len(indices),3):
            f=batch.faces.new([vv[indices[j]],vv[indices[j+2]],vv[indices[j+1]]])
            f.material_index=0
            f.smooth=True
        continue
    if kind=='M':
        nums=list(map(float,values))
        vv=[batch.verts.new(((nums[i]-950)/100,-nums[i+1]/100,(nums[i+2]-11)/100)) for i in range(0,len(nums),3)]
        def face(vertices,smooth=False):
            f=batch.faces.new(vertices)
            f.material_index=0
            f.smooth=smooth
        for i in range(len(vv)-24):
            j=i+1 if i%24!=23 else i-23
            face([vv[i],vv[i+24],vv[j+24],vv[j]],True)
        face(vv[:24])
        face(vv[-24:][::-1])
        continue
    a,b,c,p,r,h=args
    rot=Euler(tuple(math.radians(v) for v in (r,-p,-h))).to_matrix()
    corners=[batch.verts.new(loc+rot @ Vector((x*a,y*b,z*c))/200)
             for z in (-1,1) for y in (-1,1) for x in (-1,1)]
    for quad in ((0,2,3,1),(4,5,7,6),(0,1,5,4),(1,3,7,5),(3,2,6,7),(2,0,4,6)):
        face=batch.faces.new([corners[j] for j in quad])
        face.material_index=list(mats).index(col)
mesh=bpy.data.meshes.new('Hall')
for mat in mats.values(): mesh.materials.append(mat)
batch.to_mesh(mesh)
obj=bpy.data.objects.new('Hall',mesh)
scene.collection.objects.link(obj)
bevel=obj.modifiers.new('Preview edge highlights','BEVEL')
bevel.width=.002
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
if mode=='detail':
    cam.location=(-8.18,-.69,.75)
    cam.rotation_euler=(Vector((-9.42,0,.535))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=60
if mode=='annex':
    cam.location=(15.4,-5.62,.72)
    cam.rotation_euler=(Vector((25.6,-7.48,.36))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=20
if mode in ('records','threshold'):
    scene.cycles.max_bounces=2
    scene.cycles.use_light_tree=True
    scene.view_settings.exposure=-.4
    cam.location=(1.63,-.67,.87) if mode=='records' else (-2.65,.53,.72)
    target=(.63,4.04,.49) if mode=='records' else (.52,1.13,.39)
    cam.rotation_euler=(Vector(target)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=29 if mode=='records' else 19
if mode=='gallery':
    scene.cycles.max_bounces=2
    scene.view_settings.exposure=-.4
    cam.location=(32.45,15.47,1.0)
    cam.rotation_euler=(Vector((39.46,15.25,.37))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=17
if mode=='sorting':
    scene.cycles.max_bounces=3
    cam.location=(-33.24,-.35,1.58)
    cam.rotation_euler=(Vector((-17,1.45,1.43))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=18
if mode=='issue':
    scene.cycles.max_bounces=3
    cam.location=(-21.3,13.3,1.45)
    cam.rotation_euler=(Vector((-18.07,17.7,1.36))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=27
if mode=='field':
    scene.render.resolution_x=1728
    scene.render.resolution_y=784
    scene.cycles.max_bounces=4
    scene.view_settings.exposure=.25
    scene.world=bpy.data.worlds.new('Inspection')
    scene.world.color=(.2,.25,.32)
    cam.location=(-9.5,-9.,1.12)
    cam.rotation_euler=(Vector((-9.5,0.,-.08))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.type='ORTHO'
    cam.data.ortho_scale=4.91
    bpy.ops.mesh.primitive_plane_add(size=120.,location=(-9.5,0.,-1.))
    floor=bpy.data.materials.new('Reference floor')
    floor.diffuse_color=(.07,.09,.1,1.)
    bpy.context.object.data.materials.append(floor)
    for pos,energy,size,rgb in [
            ((-11.8,-3.,4.),565,4.,(1.,.92,.78)),
            ((-8.,1.9,2.6),530,3.,(.68,.86,1.)),
            ((-6.3,-2.,1.7),150,2.,(.8,.9,1.))]:
        bpy.ops.object.light_add(type='AREA',location=pos)
        lamp=bpy.context.object
        lamp.data.energy=energy
        lamp.data.size=size
        lamp.data.color=rgb
        lamp.rotation_euler=(Vector((-9.5,0,0))-lamp.location).to_track_quat('-Z','Y').to_euler()
name={'field':'field-outfits-v1','issue':'issue','sorting':'sorting','gallery':'gallery','records':'records','threshold':'threshold','annex':'annex','detail':'detail','pair':'pair','seized':'hall','equipped':'suit'}[mode]
scene.render.filepath=os.path.abspath('docs/art/'+name+'.jpg')
bpy.ops.render.render(write_still=True)
