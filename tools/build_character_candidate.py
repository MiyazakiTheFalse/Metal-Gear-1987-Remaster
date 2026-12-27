"""Build original, anonymous security guard and field operative studies from project-owned wardrobe,
anonymous study anatomy and explicitly CC0 MakeHuman eye assets.
Run: blender -b -t 6 -P tools/build_character_candidate.py -- SOURCE_DIRECTORY OUTPUT_DIRECTORY guard|operative
"""
import bpy, bmesh, math, json, sys, gzip
from pathlib import Path
from mathutils import Vector
from collections import defaultdict
import numpy as np

args=sys.argv[sys.argv.index('--')+1:]
source, out=map(Path,args[:2])
profile=args[2] if len(args)>2 else 'guard'
if profile not in ('guard','operative'):raise ValueError('Choose guard or operative')
stem='Guard' if profile=='guard' else 'Operative'
out.mkdir(parents=True,exist_ok=True); (out/'Textures').mkdir(exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.fps=24

def select(*objects):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objects:o.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
def load_glb(p):
    before=set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(p))
    new=set(bpy.data.objects)-before
    a=next(o for o in new if o.type=='ARMATURE')
    m=max((o for o in new if o.type=='MESH' and o.parent==a),key=lambda o:len(o.data.vertices))
    return a,m,new
def remove_shape_keys(o):
    if o.data.shape_keys:
        o.shape_key_clear()
def prune(o, keep):
    remove_shape_keys(o)
    bm=bmesh.new();bm.from_mesh(o.data)
    remove=[f for f in bm.faces if not keep(f)]
    bmesh.ops.delete(bm,geom=remove,context='FACES')
    loose=[v for v in bm.verts if not v.link_faces]
    bmesh.ops.delete(bm,geom=loose,context='VERTS')
    bm.to_mesh(o.data);bm.free();o.data.validate(clean_customdata=False);o.data.update()
    return o
def attach(o,arm,name):
    o.name=name; o.parent=arm; o.matrix_parent_inverse.identity()
    for mod in list(o.modifiers):o.modifiers.remove(mod)
    o.vertex_groups.clear()
    vg=o.vertex_groups.new(name='Head')
    vg.add(list(range(len(o.data.vertices))),1.0,'REPLACE')
    o.modifiers.new('Skin','ARMATURE').object=arm
    return o
def decimate(o,ratio):
    remove_shape_keys(o)
    select(o); mod=o.modifiers.new('Budgeted LOD','DECIMATE');mod.ratio=ratio
    bpy.ops.object.modifier_apply(modifier=mod.name)
    bm=bmesh.new();bm.from_mesh(o.data)
    bad=[f for f in bm.faces if f.calc_area()<1e-10]
    if bad:bmesh.ops.delete(bm,geom=bad,context='FACES')
    loose=[v for v in bm.verts if not v.link_faces]
    if loose:bmesh.ops.delete(bm,geom=loose,context='VERTS')
    bm.to_mesh(o.data);bm.free();o.data.validate(clean_customdata=False);o.data.update()
def weights(o):
    select(o)
    bpy.ops.object.vertex_group_limit_total(limit=4)
    bpy.ops.object.vertex_group_normalize_all(lock_active=False)
    missing=0
    for v in o.data.vertices:
        if not v.groups or abs(sum(x.weight for x in v.groups)-1)>1e-3:missing+=1
    if missing:raise ValueError(f'{missing} vertices missing normalized weights: {o.name}')

arm,body,wardrobe_objects=load_glb(source/'working/Field.glb')
arm.name=stem+'_Rig';body.name='Uniform'
# Body author colours are linear; preserve luminance and the existing fabric texture.
colors=body.data.color_attributes.get('Color')
for p in body.data.polygons:
    name=body.data.materials[p.material_index].name
    if not any(k in name for k in ('Shell','Webbing','Stitches','Gloves')):continue
    for li in p.loop_indices:
        c=colors.data[li].color[:]; l=.2126*c[0]+.7152*c[1]+.0722*c[2]
        if 'Shell' in name: rgb=(l*.40,l*.51,l*.62) if profile=='guard' else (l*.75,l*.72,l*.52)
        elif 'Webbing' in name: rgb=(l*.64,l*.74,l*.83) if profile=='guard' else (l*.86,l*.78,l*.61)
        elif 'Stitches' in name: rgb=(l*.75,l*.81,l*.85)
        else: rgb=(l*.77,l*.82,l*.85)
        colors.data[li].color=(*rgb,c[3])
# Technical weave micro-normal using the original periodic fabric source,
# not an invented photogrammetry capture. No effect on silhouette.
size=512
y,x=np.mgrid[0:size,0:size]; h=.055*np.sin(2*np.pi*x/8)*np.sin(2*np.pi*y/8)+.012*np.sin(2*np.pi*x/32)
dx=(np.roll(h,-1,axis=1)-np.roll(h,1,axis=1))*.5
dy=(np.roll(h,-1,axis=0)-np.roll(h,1,axis=0))*.5
n=np.stack((-dx,-dy,np.ones_like(dx)),axis=-1);n/=np.linalg.norm(n,axis=-1,keepdims=True)
normal=bpy.data.images.new('Guard_Weave_Normal',size,size,alpha=True)
normal.colorspace_settings.name='Non-Color'
rgba=np.concatenate((n*.5+.5,np.ones((size,size,1))),axis=-1)
normal.pixels.foreach_set(rgba.astype(np.float32).ravel());normal.filepath_raw=str(out/'Textures/Guard_Weave_Normal.png');normal.file_format='PNG';normal.save();normal.pack()
for m in body.data.materials:
    m.name=m.name.replace('Field •',stem+'_')
    bs=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
    if any(k in m.name for k in ('Shell','Webbing')):
        img=m.node_tree.nodes.new('ShaderNodeTexImage'); img.image=normal
        nm=m.node_tree.nodes.new('ShaderNodeNormalMap');nm.inputs['Strength'].default_value=.6
        m.node_tree.links.new(img.outputs['Color'],nm.inputs['Color']); m.node_tree.links.new(nm.outputs['Normal'],bs.inputs['Normal'])
        bs.inputs['Roughness'].default_value=.82 if 'Shell' in m.name else .76
    if 'Hardware' in m.name:bs.inputs['Metallic'].default_value=.83;bs.inputs['Roughness'].default_value=.44
    if 'Polymer' in m.name:bs.inputs['Metallic'].default_value=0;bs.inputs['Roughness'].default_value=.66

# Use the explicitly anonymous project-owned face, not a named likeness.
# Its bind pivot is identical to the outfit. Preserve its UVs and texture.
oldarm,oldface,oldobjs=load_glb(source/('study/Visitor.glb' if profile=='guard' else 'study/Field.glb'))
old_names=[m.name for m in oldface.data.materials]
def part(name, predicate):
    o=oldface.copy();o.data=oldface.data.copy();bpy.context.collection.objects.link(o)
    prune(o,lambda f: predicate(old_names[f.material_index],f))
    # Bounded jaw/cheek shaping preserves the supplied UVs, avoids eye corners.
    for v in o.data.vertices:
        a=v.co
        bump=math.exp(-((a.z-1.48)/.055)**2)
        a.x*=1.0+(.045 if profile=='guard' else -.025)*bump
        if name=='Face' and a.y<-.10: a.y-=.003*bump if profile=='guard' else -.001*bump
    return attach(o,arm,name)
face=part('Face',lambda name,f:name.startswith(('Complexion','Lips')) or (name.startswith('Skin') and all(v.co.z>1.30 for v in f.verts)))
hair=part('Hair',lambda name,f:name.startswith('Crop and beard'))
for m in list(face.data.materials):
    if m and m.name.startswith(('Complexion','Lips','Skin')):
        bs=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        bs.inputs['Roughness'].default_value=.55
        bs.inputs['Specular IOR Level'].default_value=.30
for m in list(hair.data.materials):
    if m and m.name.startswith('Crop and beard'):
        bs=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
        bs.inputs['Roughness'].default_value=.86
        bs.inputs['Specular IOR Level'].default_value=.18
# Store the pre-existing eye bounds for fitting actual licensed eyeballs.
eye_points=defaultdict(list)
for p in oldface.data.polygons:
    if old_names[p.material_index].startswith('Eyes'):
        for idx in p.vertices:
            v=oldface.data.vertices[idx].co
            eye_points[1 if v.x>0 else -1].append(tuple(v))
# Source MakeHuman CC0 eyes, preserving original iris/sclera UV topology.
verts=[];uv=[];faces=[];face_uv=[]
for l in (source/'high-poly.obj').read_text().splitlines():
    parts=l.split()
    if not parts:continue
    if parts[0]=='v':verts.append(tuple(map(float,parts[1:4])))
    elif parts[0]=='vt':uv.append(tuple(map(float,parts[1:3])))
    elif parts[0]=='f':
        values=[v.split('/') for v in parts[1:]]
        faces.append([int(v[0])-1 for v in values]);face_uv.append([int(v[1])-1 for v in values])
v=np.asarray(verts); fitted=np.zeros_like(v)
for side in (-1,1):
    region=v[:,0]*side>0; block=v[region];mn=block.min(0);mx=block.max(0);center=(mn+mx)*.5
    prior=np.asarray(eye_points[side]); c=(prior.max(0)+prior.min(0))*.5
    norm=(block-center)/((mx-mn)*.5)
    fitted[region,0]=c[0]+norm[:,0]*.0122
    fitted[region,1]=prior[:,1].min()+.0102-norm[:,2]*.011
    fitted[region,2]=c[2]+norm[:,1]*.0135
mesh=bpy.data.meshes.new('CC0_Fitted_Eyes');mesh.from_pydata(fitted.tolist(),[],faces);mesh.update()
# Conversion x,z,-y is right handed; preserve source face winding and UV.
uvl=mesh.uv_layers.new(name='UVMap')
for p,ids in zip(mesh.polygons,face_uv):
    for li,idx in zip(p.loop_indices,ids):uvl.data[li].uv=uv[idx]
    p.use_smooth=True
eye=bpy.data.objects.new('Eyes',mesh);bpy.context.collection.objects.link(eye)
mat=bpy.data.materials.new('Guard_CC0_BrownEyes');mat.use_nodes=True
nodes=mat.node_tree.nodes; bs=nodes.get('Principled BSDF');bs.inputs['Roughness'].default_value=.38;bs.inputs['Specular IOR Level'].default_value=.25
img=nodes.new('ShaderNodeTexImage');img.image=bpy.data.images.load(str(source/'brown_eye.png'));img.image.pack()
mat.node_tree.links.new(img.outputs['Color'],bs.inputs['Base Color'])
mat.node_tree.links.new(img.outputs['Alpha'],bs.inputs['Alpha'])
eye.data.materials.append(mat);attach(eye,arm,'Eyes')
# Source unused study objects removed; we do not ship the old rig or identity.
for o in oldobjs:
    if o.name in bpy.data.objects:bpy.data.objects.remove(o,do_unlink=True)
for o in wardrobe_objects:
    if o not in (arm,body) and o.name in bpy.data.objects:bpy.data.objects.remove(o,do_unlink=True)
# Budget source surfaces, with face and eyes retained at full resolution.
decimate(body,.76);decimate(hair,.32)
select(body,face,hair,eye);bpy.ops.object.join()
body.name=f'SK_{stem}Candidate_LOD0'
select(body);bpy.ops.object.material_slot_remove_unused()
# Ensure normals and common armature attachment.
for p in body.data.polygons:p.use_smooth=True
weights(body)
# Keep supplied clips distinct, exact names and measured state truth.
mapping={'Look':'Idle','Walk':'Walk','Run':'Run','Low':'CrouchWalk'}
for tr in arm.animation_data.nla_tracks:
    if tr.name in mapping:
        name=mapping[tr.name];tr.name=name;tr.strips[0].name=name;tr.strips[0].action.name=name
        tr.mute=True
arm.animation_data.action=None
for pb in arm.pose.bones:pb.matrix_basis.identity()
bpy.context.view_layer.update()
# Match one common skeleton and preserve separate exchange LODs.
lods=[body]
for i,ratio in [(1,.52),(2,.25)]:
    o=body.copy();o.data=body.data.copy();bpy.context.collection.objects.link(o)
    o.name=f'SK_{stem}Candidate_LOD{i}';decimate(o,ratio);weights(o);lods.append(o)
for i,o in enumerate(lods):
    o.data.calc_loop_triangles()
    print('LOD',i,len(o.data.vertices),len(o.data.loop_triangles))
    select(o,arm)
    bpy.ops.export_scene.fbx(filepath=str(out/f'SK_{stem}Candidate_LOD{i}.fbx'),use_selection=True,
        object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,apply_unit_scale=True,
        axis_forward='-Y',axis_up='Z',path_mode='COPY',embed_textures=True)
    o.hide_render=i!=0
    o.hide_set(i!=0)
# Animated GLB for reliable embedded PBR material/vertex colour review and motion takes.
select(body,arm)
for tr in arm.animation_data.nla_tracks:tr.mute=False
bpy.ops.export_scene.gltf(filepath=str(out/(stem+'Candidate.glb')),export_format='GLB',use_selection=True,
    export_animations=True,export_animation_mode='NLA_TRACKS',export_all_influences=False,
    export_texcoords=True,export_normals=True,export_materials='EXPORT',export_image_format='AUTO',
    export_force_sampling=True)
for tr in arm.animation_data.nla_tracks:tr.mute=True
for pb in arm.pose.bones:pb.matrix_basis.identity()
bpy.context.view_layer.update()
# Export each named source take to a separate armature-only FBX alongside the GLB.
(out/'Animations').mkdir(exist_ok=True)
for track in arm.animation_data.nla_tracks:
    action=track.strips[0].action
    arm.animation_data.action=action
    scene.frame_start=math.floor(action.frame_range[0]);scene.frame_end=math.ceil(action.frame_range[1])
    scene.frame_set(scene.frame_start)
    select(arm)
    bpy.ops.export_scene.fbx(filepath=str(out/'Animations'/(track.name+'.fbx')),use_selection=True,
        object_types={'ARMATURE'},add_leaf_bones=False,bake_anim=True,bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0,
        axis_forward='-Y',axis_up='Z')
arm.animation_data.action=None
scene.frame_start=1;scene.frame_end=97;scene.frame_set(1)
for pb in arm.pose.bones:pb.matrix_basis.identity()
bpy.context.view_layer.update()
# Save exchange material inputs explicitly as well as packed textures in the blend.
for im in bpy.data.images:
    if im.type=='IMAGE' and im.size[0] and im.name not in ('Render Result','Viewer Node'):
        try:
            if im.packed_file:
                suffix='.jpg' if im.file_format=='JPEG' else '.png'
                safe=''.join(c if c.isalnum() or c in '_-' else '_' for c in im.name.rsplit('.',1)[0])
                path=out/'Textures'/(safe+suffix)
                if not path.exists():path.write_bytes(im.packed_file.data)
        except Exception as e:print('texture bookkeeping',im.name,e)
# Render non-game review only.
def mat_simple(name,col,roughness):
    m=bpy.data.materials.new(name);m.diffuse_color=(*col,1);m.use_nodes=True
    b=m.node_tree.nodes.get('Principled BSDF');b.inputs['Base Color'].default_value=(*col,1);b.inputs['Roughness'].default_value=roughness
    return m
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.008))
floor=bpy.context.object;floor.name='Review Floor';floor.data.materials.append(mat_simple('Studio_Floor',(.055,.066,.08),.78))
def point(o,t):o.rotation_euler=(Vector(t)-o.location).to_track_quat('-Z','Y').to_euler()
def area(name,loc,energy,size,col,aim):
    bpy.ops.object.light_add(type='AREA',location=loc);o=bpy.context.object;o.name=name;o.data.energy=energy;o.data.shape='DISK';o.data.size=size;o.data.color=col;point(o,aim)
area('Softbox',(-2.5,-3,3.3),650,3,(.86,.93,1),(0,0,1.05))
area('Fill',(2,-1.8,2.1),350,2.6,(1,.86,.73),(0,0,1.15))
area('Rim',(0,2.4,2.9),550,2,(.67,.79,1),(0,0,1.2))
scene.world=bpy.data.worlds.new('Review World');scene.world.color=(.12,.12,.12)
bpy.ops.object.camera_add(location=(2.65,-5.2,2.0));cam=bpy.context.object;scene.camera=cam;point(cam,(0,0,.9));cam.data.type='ORTHO';cam.data.ortho_scale=2.1
scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=24;scene.cycles.use_denoising=False;scene.render.resolution_x=720;scene.render.resolution_y=920;scene.render.resolution_percentage=100
scene.render.image_settings.file_format='PNG';scene.view_settings.view_transform='AgX'
select(body);bpy.ops.file.pack_all();bpy.ops.wm.save_as_mainfile(filepath=str(out/(stem+'Candidate.blend')))
scene.render.filepath=str(out/(stem+'_Full.png'));bpy.ops.render.render(write_still=True)
cam.location=(.45,-2,1.69);point(cam,(0,-.06,1.55));cam.data.ortho_scale=.51
scene.render.resolution_x=720;scene.render.resolution_y=720;scene.render.filepath=str(out/(stem+'_Detail.png'));bpy.ops.render.render(write_still=True)
# Leave clean full-body review view, packed image sources, and all four NLA takes.
cam.location=(2.65,-5.2,2.0);point(cam,(0,0,.9));cam.data.ortho_scale=2.1
scene.render.resolution_x=1000;scene.render.resolution_y=1280
stats={'lod_triangles':[len(o.data.loop_triangles) for o in lods],
       'lod_vertices':[len(o.data.vertices) for o in lods],
       'bones':len(arm.data.bones),'actions':[tr.name for tr in arm.animation_data.nla_tracks],
       'height_m':max(v.co.z for v in body.data.vertices)-min(v.co.z for v in body.data.vertices),
       'bottom_m':min(v.co.z for v in body.data.vertices),'runtime_approved':False}
(out/'BuildReport.json').write_text(json.dumps(stats,indent=2))
print('BUILD REPORT',stats)
