"""Blender 4.3. Run from project root. Preview of the cab insert, not an engine capture."""
import bpy,math,tempfile,os,subprocess
from mathutils import Vector
from pathlib import Path
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=int(os.getenv('SAMPLES',3))
s.cycles.max_bounces=0
s.cycles.use_denoising=False
s.render.use_persistent_data=True
s.render.resolution_x=960
s.render.resolution_y=432
s.render.resolution_percentage=75
s.render.image_settings.file_format='JPEG'
s.render.image_settings.quality=95
s.view_settings.look='AgX - Medium High Contrast'
s.world=bpy.data.worlds.new('Dusk')
s.world.color=(.055,.08,.115)
folder=Path(os.getenv('OUTPUT','/tmp/len'))
folder.mkdir(exist_ok=True,parents=True)
def material(name,c,metal=0,emission=0):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    shader=m.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=(*c,1)
    shader.inputs['Metallic'].default_value=metal
    shader.inputs['Roughness'].default_value=.41
    if emission:
        shader.inputs['Emission Color'].default_value=(*c,1)
        shader.inputs['Emission Strength'].default_value=emission
    return m
iron=material('Steel',(.058,.083,.098),.58)
rail=material('Oxide primer',(.36,.092,.025),.45)
brass=material('Tongue',(.73,.38,.088),.69)
lamp=material('Frosted tube',(.52,.85,1),0,4)
warm=material('Late shift',(1,.37,.095),0,3)
def box(at,size,m):
    bpy.ops.mesh.primitive_cube_add(size=1,location=at)
    obj=bpy.context.object
    obj.dimensions=size
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    obj.data.materials.append(m)
    b=obj.modifiers.new('Rolled edge','BEVEL')
    b.width=min(min(size)*.12,.012)
    b.segments=2
    return obj
def light(at,colour,power,size,target=(0,0,1.36)):
    bpy.ops.object.light_add(type='AREA',location=at)
    obj=bpy.context.object
    obj.rotation_euler=(Vector(target)-obj.location).to_track_quat('-Z','Y').to_euler()
    obj.data.energy=power
    obj.data.color=colour
    obj.data.shape='DISK'
    obj.data.size=size
    return obj
with tempfile.TemporaryDirectory() as tmp:
    exe=tmp+'/rig'
    subprocess.run(['g++','-std=c++17','tools/foundry_preview.cpp','-o',exe],check=True)
    rows=subprocess.check_output([exe,'foreman'],text=True).splitlines()
parts=[([],[],[]),([],[],[])]
for row in rows:
    k,*fields=row.split()
    if k=='C':
        v=list(map(float,fields))
        paint.extend([tuple(v[j:j+3]+[1]) for j in range(0,len(v),4)])
        continue
    if k=='I':
        j=fields.index('|')
        v=list(map(float,fields[1:j]));ind=list(map(int,fields[j+1:]))
        verts,faces,paint=parts[1];a=len(verts)
        verts.extend([(v[h]/100,-v[h+1]/100,v[h+2]/100) for h in range(0,len(v),3)])
        faces.extend([(a+ind[h],a+ind[h+2],a+ind[h+1]) for h in range(0,len(ind),3)])
        continue
    assert k=='M'
    v=list(map(float,fields[1:]))
    points=[(v[j]/100,-v[j+1]/100,v[j+2]/100) for j in range(0,len(v),3)]
    verts,faces,paint=parts[int(max(p[2] for p in points)>-.04)]
    a=len(verts);verts.extend(points)
    for i in range(a,len(verts)-24):
        n=i+1 if (i-a)%24!=23 else i-23
        faces.append((i,i+24,n+24,n))
    faces.extend([tuple(range(a,a+24)),tuple(reversed(range(len(verts)-24,len(verts))))])
for verts,faces,paint in parts:
    mesh=bpy.data.meshes.new('Len')
    mesh.from_pydata(verts,[],faces)
    obj=bpy.data.objects.new('Len',mesh)
    s.collection.objects.link(obj)
    obj.location.z=1.07
    for poly in mesh.polygons:poly.use_smooth=len(poly.vertices)==4
    attr=mesh.color_attributes.new(name='Dye',type='FLOAT_COLOR',domain='POINT')
    for pixel,c in zip(attr.data,paint):pixel.color=c
    m=material('Workwear',(.2,.2,.2))
    nodes=m.node_tree.nodes
    vc=nodes.new('ShaderNodeVertexColor');vc.layer_name='Dye'
    m.node_tree.links.new(vc.outputs[0],nodes.get('Principled BSDF').inputs['Base Color'])
    mesh.materials.append(m)
torso=obj
box((0,0,0),(3.10,2.65,.36),iron)
box((0,0,2.15),(3.18,2.70,.19),iron)
for i in [-1,1]:
    for j in [-1,1]:
        box((1.35*i,1.1*j,1.12),(.14,.14,2.15),rail)
        for z in [.31,1.96]:box((1.35*i,1.1*j,z),(.17,.17,.1),iron)
    box((0,i*1.1,.82),(2.7,.06,.064),iron)
    box((0,i*.76,2.045),(1.7,.046,.023),lamp)
    box((1.56,i*.85,.045),(.02,.7,.035),warm)
hammers=[]
for i in [-1,1]:
    box((1.05,i*.42,.32),(.24,.40,.44),iron)
    hammers.append(box((1.19,i*.42,.44),(.06,.22,.34),brass))
for j in range(-10,11):
    box((-3.9,j*.6,1.1),(.3,.56,7),iron)
    box((-3.7,j*.6,2.),(.07,.025,4.5),rail)
    box((-3.67,j*.6,.95),(.02,.4,.062),lamp if j%3 else warm)
light((-.93,-.6,1.95),(.19,.65,1),160,.72)
light((1.8,-1.2,1.83),(.8,.93,1),65,1.25)
key=light((1.33,.94,1.74),(1,.48,.18),100,.85)
light((2,.2,.29),(1,.49,.12),40,1,(1.18,0,.35))
bpy.ops.object.camera_add()
cam=s.camera=bpy.context.object
fps=15
for i in range(87):
    if os.getenv('PROOF') and i not in [0,86]:continue
    t=i/fps
    u=t/5.8;u=u*u*(3-2*u)
    hit=[math.exp(-8*(t-k)) if t>=k else 0 for k in (1.12,1.67)]
    for a,h in zip(hammers,hit):a.rotation_euler.y=math.radians(38*h)
    key.data.energy=100+180*sum(hit)
    torso.rotation_euler.y=math.radians(5+6*sum(hit)-5*u)
    cam.location=(3.94-1.75*u,.81-.75*u,.90+.69*u)
    cam.rotation_euler=(Vector((.58-.48*u,0,.91+.60*u))-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.angle=math.radians(60-20*u)
    s.render.filepath=str(folder.resolve()/('%03d.jpg'%i))
    bpy.ops.render.render(write_still=True)
