"""Rebuild the textured in-place rig studies with C++20, NumPy and SciPy."""
import argparse
from collections import defaultdict
from pathlib import Path
import json
import struct
import subprocess
import tempfile
import numpy as np
from scipy.spatial.transform import Rotation

ROOT = Path(__file__).resolve().parents[1]
# Left-handed centimetres to right-handed glTF metres, feet on the floor.
BASIS = np.array([[0,-1,0],[0,0,1],[1,0,0]])
ORIGIN = np.array([0.,0.,88.95])
PIVOTS = np.asarray([[0,0,-88.95],[0,0,-9],[5,0,53],[0,-13,-79],[0,13,-79],
                     [0,-13,-44],[0,13,-44],[0,-10,-9],[0,10,-9],[3,-22,42],
                     [3,22,42],[-1.5,-26,12.6],[-1.5,26,12.6]])
BONES = ['Root','Chest','Head','Foot.L','Foot.R','Calf.L','Calf.R','Thigh.L',
         'Thigh.R','UpperArm.L','UpperArm.R','Forearm.L','Forearm.R']
PARENTS = [-1,0,1,5,6,7,8,0,0,1,1,9,10]
TEXTURES = ['portraits_v1','ripstop_v1']


def read_mesh(exe, style):
    text = subprocess.check_output([exe, style], text=True)
    clips = defaultdict(list)
    sections = []
    for line in text.splitlines():
        if line.startswith('p '):
            _, tag, t, values = line.split(' ',3)
            clips[tag].append((float(t),np.fromstring(values,sep=' ').reshape(len(BONES),7)))
        elif line.startswith('s '):
            sections.append((tuple(map(int,line[2:].split())),[],[]))
        else:
            sections[-1][1 if line[0]=='v' else 2].append(line[2:])
    return sections,clips


def loft(n):
    faces = []
    for a in range(n-24):
        b = a+1 if a%24!=23 else a-23
        faces.extend([[a,b,a+24],[b,b+24,a+24]])
    for k in range(1,23):
        faces.extend([[0,k+1,k],[n-24,n-24+k,n-23+k]])
    return np.array(faces)


def materials(finish,texture,part):
    if texture==1:
        return ('Lips',.41,0) if finish in (18,19) else ('Complexion',.52,0)
    if texture==2:
        return 'Ripstop',.82,0
    if part==2 and finish in (0,8,20):
        return 'Eyes',.17,0
    if finish==15:
        return 'Crop and beard',.78,0
    if finish in (13,14):
        return 'Skin',.63,0
    if finish==2:
        return 'Brushed hardware',.37,.68
    if finish==11:
        return 'Visor',.18,.12
    return 'Gear',.64,0


def expressions(v, name):
    """Additive model-space lid and upper-face controls for the rig studies."""
    x,y,z=v[:,:3].T
    eye=np.abs(y)-3.14
    # Restrict displacement to the forward half of the orbit. Lid rims meet
    # over the corneal surface, with most of the travel in the upper lid.
    ring=np.clip((x-14.4)/1.48,0,1)*np.clip((1.75-np.abs(eye))/.74,0,1)
    upper=np.clip((z-70.0)/.28,0,1)
    top=np.exp(-((z-70.35)/.80)**2)
    bottom=np.exp(-((z-69.64)/.48)**2)
    delta=np.zeros((len(v),3))
    brow=np.zeros_like(delta)
    if name=='Complexion':
        delta[:,2]=ring*(-.71*top*upper+.19*bottom*(1.-upper))
        delta[:,0]=ring*(.19*top*upper+.115*bottom*(1.-upper))
        brow[:,2]=.31*np.exp(-((z-71.78)/.91)**2-(eye/2.3)**2)*np.clip((x-14.)/2.,0,1)
        brow[:,1]=np.sign(y)*.10*brow[:,2]
    if name=='Eyes':
        delta[:,0]=-.13
    return [delta*(y[:,None]<0),delta*(y[:,None]>=0),brow]


def export(exe,style,dest):
    sections,clips=read_mesh(exe,style)
    doc={'asset':{'version':'2.0','generator':'Foundry | Field surface study 1',
                  'copyright':'Original character study. Base anatomy derived from MakeHuman CC0. Generated texture references.'},
         'nodes':[],'accessors':[],'bufferViews':[],'animations':[],'materials':[],
         'images':[],'textures':[],'samplers':[{'wrapS':33071,'wrapT':33071},
                                            {'wrapS':33648,'wrapT':33648}]}
    data=bytearray()

    def view(b):
        data.extend(bytes(-len(data)%4))
        doc['bufferViews'].append({'buffer':0,'byteOffset':len(data),'byteLength':len(b)})
        data.extend(b)
        return len(doc['bufferViews'])-1

    def acc(a,kind,bounds=False):
        a=np.ascontiguousarray(a)
        assert np.isfinite(a).all()
        item={'bufferView':view(a.tobytes()),'count':len(a),'type':kind,
              'componentType':{'float32':5126,'uint8':5121,'uint16':5123,'uint32':5125}[str(a.dtype)]}
        if bounds:
            item.update(min=a.min(axis=0).reshape(-1).tolist(),max=a.max(axis=0).reshape(-1).tolist())
        doc['accessors'].append(item)
        return len(doc['accessors'])-1

    for i,name in enumerate(TEXTURES):
        source=ROOT/'assets/production_art'/(name+'.png')
        doc['images'].append({'name':name,'mimeType':'image/png','bufferView':view(source.read_bytes())})
        doc['textures'].append({'sampler':i,'source':i})

    # Preserve region membership even where a loose hand crosses a pocket.
    groups=defaultdict(list)
    for (part,finish,texture),vs,fs in sections:
        v=np.fromstring(' '.join(vs),sep=' ').reshape(-1,9)
        f=np.fromstring(' '.join(fs),sep=' ',dtype=int).reshape(-1,3) if fs else loft(len(v))
        assert len(v) and f.min()>=0 and f.max()<len(v)
        groups[materials(finish,texture,part)+(texture,)].append((part,v,f))

    prim=[]
    total=0
    for (name,rough,metal,texture),group in groups.items():
        verts,parts,faces=[],[],[]
        offset=0
        for part,v,f in group:
            verts.append(v)
            parts.extend([part]*len(v))
            faces.append(f[:,::-1]+offset)
            offset+=len(v)
        v=np.vstack(verts)
        pos=(v[:,:3]+ORIGIN)@BASIS.T*.01
        f=np.vstack(faces)
        a,b,c=pos[f].transpose(1,0,2)
        normals=np.cross(b-a,c-a)
        valid=np.linalg.norm(normals,axis=1)>1.e-13
        f=f[valid]
        n=np.zeros_like(pos)
        for col in f.T:
            np.add.at(n,col,normals[valid])
        n[np.linalg.norm(n,axis=1)<1.e-13]=[0,1,0]
        n/=np.linalg.norm(n,axis=1)[:,None]
        if texture==1:
            # A shared vertex on the rear meridian gets one UV per chart.
            # Split after accumulating normals to keep the seam smooth.
            extra={}
            for tri in f[np.ptp(v[f,7],axis=1)>.5]:
                for k in tri:
                    if v[k,7]>.5:
                        extra[int(k)]=len(v)+len(extra) if k not in extra else extra[k]
            for i in np.flatnonzero(np.ptp(v[f,7],axis=1)>.5):
                f[i]=[extra.get(k,k) for k in f[i]]
            if extra:
                add=list(extra)
                dup=v[add].copy()
                dup[:,7]=1.-dup[:,7]
                v=np.vstack([v,dup])
                pos=np.vstack([pos,pos[add]])
                n=np.vstack([n,n[add]])
                parts.extend([parts[k] for k in add])
        ids=np.zeros((len(v),4),dtype='uint8')
        ids[:,0]=parts
        weights=np.zeros((len(v),4),dtype='f')
        weights[:,0]=1
        attr={'POSITION':acc(pos.astype('f'),'VEC3',True),'NORMAL':acc(n.astype('f'),'VEC3'),
              'COLOR_0':acc(np.clip(v[:,3:6],0,1).astype('f'),'VEC3'),
              'JOINTS_0':acc(ids,'VEC4'),'WEIGHTS_0':acc(weights,'VEC4')}
        pbr={'metallicFactor':metal,'roughnessFactor':rough}
        if texture:
            attr['TEXCOORD_0']=acc(v[:,7:9].astype('f'),'VEC2')
            pbr['baseColorTexture']={'index':texture-1}
        doc['materials'].append({'name':name,'pbrMetallicRoughness':pbr,'doubleSided':name=='Crop and beard'})
        prim.append({'attributes':attr,'indices':acc(f.flatten().astype('uint16' if len(v)<65535 else 'uint32'),'SCALAR'),
                     'material':len(prim)})
        if style!='uniform':
            prim[-1]['targets']=[{'POSITION':acc((d@BASIS.T*.01).astype('f'),'VEC3',True)}
                                  for d in expressions(v,name)]
        total+=len(f)

    doc['meshes']=[{'name':style,'primitives':prim}]
    if style!='uniform':
        doc['meshes'][0].update(weights=[0.,0.,0.],extras={'targetNames':['Blink.L','Blink.R','BrowLift']})
    origins=(PIVOTS+ORIGIN)@BASIS.T*.01
    for i,bone in enumerate(BONES):
        parent=PARENTS[i]
        node={'name':bone,'translation':(origins[i]-(origins[parent] if parent>=0 else 0)).tolist()}
        children=[j for j,p in enumerate(PARENTS) if p==i]
        if children:
            node['children']=children
        doc['nodes'].append(node)
    mat=np.repeat(np.eye(4)[None,:,:],len(BONES),axis=0)
    mat[:,3,:3]=-origins
    doc['skins']=[{'skeleton':0,'joints':list(range(len(BONES))),'inverseBindMatrices':acc(mat.astype('f'),'MAT4')}]
    doc['scenes']=[{'nodes':[0,len(BONES)]}]
    doc['scene']=0
    doc['nodes'].append({'name':style,'mesh':0,'skin':0})

    for title,clip in clips.items():
        ani={'name':title,'samplers':[],'channels':[]}
        times=acc(np.array([t for t,_ in clip],dtype='f'),'SCALAR',True)
        frames=np.stack([frame for _,frame in clip])
        rot=Rotation.from_quat(frames[:,:,3:].reshape(-1,4)).as_matrix().reshape(len(clip),-1,3,3)
        xyz=frames[:,:,:3]+np.einsum('tbij,bj->tbi',rot,PIVOTS)
        # Head is already local in the C++ pose. All other regions are
        # absolute. Reconstruct local joint channels around their real pivots.
        for i,parent in enumerate(PARENTS[1:],1):
            if i==2:
                delta=xyz[:,i]-PIVOTS[parent]
                r=rot[:,i]
            else:
                inv=rot[:,parent].transpose(0,2,1)
                delta=(inv@(xyz[:,i]-xyz[:,parent])[:,:,None])[:,:,0]
                r=inv@rot[:,i]
            q=Rotation.from_matrix(BASIS@r@BASIS.T).as_quat()
            for j in range(1,len(q)):
                if q[j]@q[j-1]<0:
                    q[j]*=-1
            for key,values,kind in [('translation',delta@BASIS.T*.01,'VEC3'),('rotation',q,'VEC4')]:
                ani['channels'].append({'sampler':len(ani['samplers']),'target':{'node':i,'path':key}})
                ani['samplers'].append({'input':times,'output':acc(values.astype('f'),kind),'interpolation':'LINEAR'})
        if style!='uniform':
            if title=='Look':
                start=1.41 if style!='visitor' else 2.34
                keys=[(0.,0.,0.,.12),(.80,0.,0.,.52),(start,0.,0.,.31),
                      (start+.047,.53,.44,.27),(start+.084,1.,1.,.24),
                      (start+.126,1.,1.,.22),(start+.188,.39,.47,.26),
                      (start+.284,0.,0.,.29),(3.48,0.,0.,.09),(4.,0.,0.,.12)]
            else:
                keys=[(0.,0.,0.,0.),(clip[-1][0],0.,0.,0.)]
            keys=np.asarray(keys,dtype='f')
            ani['channels'].append({'sampler':len(ani['samplers']),'target':{'node':len(BONES),'path':'weights'}})
            ani['samplers'].append({'input':acc(keys[:,0],'SCALAR',True),
                                    'output':acc(keys[:,1:].flatten(),'SCALAR'),'interpolation':'LINEAR'})
        doc['animations'].append(ani)
    data.extend(bytes(-len(data)%4))
    doc['buffers']=[{'byteLength':len(data)}]
    header=json.dumps(doc,separators=(',',':')).encode()
    header+=b' '*(-len(header)%4)
    dest.write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(header)+len(data),len(header),b'JSON')+
                     header+struct.pack('<I4s',len(data),b'BIN\0')+data)
    print(dest,total,'triangles',len(BONES),'joints',list(clips))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory',type=Path)
    parser.add_argument('--styles',nargs='+',default=['field','visitor'],choices=['field','visitor','shirt','work','uniform'])
    args=parser.parse_args()
    args.directory.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        binary=Path(tmp)/'field'
        subprocess.run(['g++','-std=c++20','-O2',str(ROOT/'tools/export_field_surface.cpp'),'-o',binary],check=True)
        for variant in args.styles:
            export(binary,variant,args.directory/(variant.title()+'.glb'))
