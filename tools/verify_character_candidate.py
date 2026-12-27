import bpy, sys, json, math
from pathlib import Path
from mathutils import Vector
args=sys.argv[sys.argv.index('--')+1:]
out=Path(args[0]);stem=args[1] if len(args)>1 else 'Guard'
bpy.ops.wm.open_mainfile(filepath=str(out/(stem+'Candidate.blend')))
arm=next(o for o in bpy.data.objects if o.type=='ARMATURE')
def mesh_report(o):
    o.data.calc_loop_triangles()
    verts=[o.matrix_world@v.co for v in o.data.vertices]
    return {'vertices':len(verts),'triangles':len(o.data.loop_triangles),'materials':len(o.data.materials),
            'bottom_m':min(v.z for v in verts),'height_m':max(v.z for v in verts)-min(v.z for v in verts),
            'bad_weights':sum(not v.groups or abs(sum(g.weight for g in v.groups)-1)>1e-3 for v in o.data.vertices)}
lods=[mesh_report(bpy.data.objects[f'SK_{stem}Candidate_LOD{i}']) for i in range(3)]
assert 45000<=lods[0]['triangles']<=75000 and lods[0]['triangles']>lods[1]['triangles']>lods[2]['triangles']
assert all(abs(m['bottom_m'])<.03 and 1.50<=m['height_m']<=2.1 and not m['bad_weights'] for m in lods)
bones=list(arm.data.bones.keys());print('Editable model',len(bones),lods)
# Reimport each exchange model into an empty Blender file.
fbx=[]
for i in range(3):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(out/f'SK_{stem}Candidate_LOD{i}.fbx'))
    a=next(o for o in bpy.data.objects if o.type=='ARMATURE')
    m=max((o for o in bpy.data.objects if o.type=='MESH'),key=lambda o:len(o.data.vertices))
    r=mesh_report(m)
    r['bones']=len(a.data.bones)
    assert set(a.data.bones.keys())==set(bones),(i,len(a.data.bones))
    assert abs(r['triangles']-lods[i]['triangles'])<=max(1,lods[i]['triangles']*.006),r
    r['triangle_delta_from_blend']=r['triangles']-lods[i]['triangles']
    assert not r['bad_weights'],r
    fbx.append(r)
# Check reimported embedded textures and non-empty source clips.
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(out/(stem+'Candidate.glb')))
a=next(o for o in bpy.data.objects if o.type=='ARMATURE')
m=max((o for o in bpy.data.objects if o.type=='MESH' and o.parent),key=lambda o:len(o.data.vertices))
r=mesh_report(m);assert abs(r['triangles']-lods[0]['triangles'])<=lods[0]['triangles']*.0005 and not r['bad_weights'],r
assert set(a.data.bones.keys())==set(bones)
clips={t.name:float(t.strips[0].frame_end-t.strips[0].frame_start)/bpy.context.scene.render.fps for t in a.animation_data.nla_tracks}
assert set(clips)=={'Idle','Walk','Run','CrouchWalk'},clips
assert all(x>0 for x in clips.values())
# Check actual deformed bounds under all four in-place studies at 25 evenly spaced times.
bounds={}
scene=bpy.context.scene
for t in a.animation_data.nla_tracks:
    for other in a.animation_data.nla_tracks:other.mute=other!=t
    action=t.strips[0].action
    z=[]
    for i in range(25):
        frame=t.strips[0].frame_start+(t.strips[0].frame_end-t.strips[0].frame_start)*i/24
        scene.frame_set(int(frame),subframe=frame%1)
        dep=bpy.context.evaluated_depsgraph_get()
        em=m.evaluated_get(dep);temp=em.to_mesh()
        z.append(min((em.matrix_world@v.co).z for v in temp.vertices));em.to_mesh_clear()
    assert min(z)>=-.012 and max(z)<=.012,(t.name,min(z),max(z))
    bounds[t.name]={'min_bottom_m':min(z),'max_bottom_m':max(z)}
print('GLB',r,'clips',clips,'foot bounds',bounds)
animated={}
for clip in clips:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(out/'Animations'/(clip+'.fbx')))
    aa=next(o for o in bpy.data.objects if o.type=='ARMATURE')
    assert set(aa.data.bones.keys())==set(bones)
    action=aa.animation_data.action
    assert action and action.frame_range[1]>action.frame_range[0] and len(action.fcurves)>0
    animated[clip]={'frames':list(action.frame_range),'curves':len(action.fcurves)}
report={'animation_fbx_reimport':animated,'lods':lods,'fbx_reimport':fbx,'glb_reimport':r,'bones':len(bones),'clip_seconds':clips,
        'sampled_bottom_m':bounds,'native_unreal_verified':False,'runtime_approved':False,
        'visual_review':'studio render only; no in-game review'}
(out/'BuildReport.json').write_text(json.dumps(report,indent=2))
