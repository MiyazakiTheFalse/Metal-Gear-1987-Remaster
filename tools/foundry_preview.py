"""Run from repository root with blender -b -t 8 -P tools/foundry_preview.py."""
import bpy, bmesh, math, os, subprocess, tempfile
from mathutils import Vector, Euler
from pathlib import Path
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
mode=os.getenv('POSE','pair')
works=mode in ('gallery','lanes')
steel={}
def housing(name,col,loc,scale,yaw):
    # Read the checked source triangles directly to retain the UE centimetre
    # basis and per-corner UVs. A Y reflection also reverses face winding.
    if name not in steel:
        points=[];uv=[];faces=[];loops=[]
        for line in (Path('assets/production_meshes')/(name+'.obj')).read_text().splitlines():
            if line.startswith("v "):
                x,y,z=map(float,line.split()[1:])
                points.append((x/100,-y/100,z/100))
            if line.startswith("vt "):uv.append(tuple(map(float,line.split()[1:])))
            if line.startswith("f "):
                face=[tuple(map(int,v.split('/'))) for v in reversed(line.split()[1:])]
                faces.append([i-1 for i,_,_ in face])
                loops.extend(uv[j-1] for _,j,_ in face)
        data=bpy.data.meshes.new(name)
        data.from_pydata(points,[],faces)
        layer=data.uv_layers.new(name="Local")
        for corner,pair in zip(layer.data,loops):corner.uv=pair
        mat=mats[col].copy()
        nodes=mat.node_tree.nodes
        base=nodes.get('Principled BSDF')
        tex=nodes.new('ShaderNodeTexImage')
        tex.image=bpy.data.images.load(os.path.abspath('assets/production_art/steel_albedo_v1.png'),check_existing=True)
        tex.extension='MIRROR'
        tint=nodes.new('ShaderNodeMixRGB')
        tint.blend_type='MULTIPLY';tint.inputs[0].default_value=1
        tint.inputs[1].default_value=tuple(x*2.4 for x in base.inputs['Base Color'].default_value[:3])+(1.,)
        mat.node_tree.links.new(tex.outputs['Color'],tint.inputs[2])
        mat.node_tree.links.new(tint.outputs[0],base.inputs['Base Color'])
        base.inputs['Roughness'].default_value=.48
        base.inputs['Metallic'].default_value=.68
        data.materials.append(mat)
        steel[name]=data
    ob=bpy.data.objects.new(name,steel[name])
    scene.collection.objects.link(ob)
    ob.location=loc;ob.scale=scale;ob.rotation_euler.z=math.radians(-yaw)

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
    x,y,z,*args=map(float,values[:3] if kind in ("I","G") else values)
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
        if works and col in ('28363c','637479','235055'):
            rough,metal={'28363c':(.49,.72),'637479':(.37,.78),'235055':(.51,.15)}[col]
            shader.inputs['Roughness'].default_value=rough
            shader.inputs['Metallic'].default_value=metal
        if col=='eaffff':
            shader.inputs['Emission Color'].default_value=(*color,1)
            shader.inputs['Emission Strength'].default_value=4
        mats[col]=mat
    if kind=='G':
        housing(values[-1],col,loc,tuple(map(float,values[3:6])),float(values[6]))
        continue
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
if mode=='lanes':
    scene.cycles.max_bounces=3
    scene.view_settings.exposure=.2
    cam.location=(35.1,7.8,.62)
    cam.rotation_euler=(Vector((39.2,8.,.93))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.lens=21
if mode=='gallery':
    scene.cycles.max_bounces=3
    scene.view_settings.exposure=-.4
    cam.location=(35.6,14.21,.72)
    cam.rotation_euler=(Vector((42.25,16.28,.72))-cam.location).to_track_quat('-Z','Y').to_euler()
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
name={'field':'field-outfits-v1','issue':'issue','sorting':'sorting','gallery':'works-gallery-v1','lanes':'works-shutter-v1','records':'records','threshold':'threshold','annex':'annex','detail':'detail','pair':'pair','seized':'hall','equipped':'suit'}[mode]
scene.render.filepath=os.path.abspath('docs/art/'+name+'.jpg')
bpy.ops.render.render(write_still=True)
