"""Export the original disarmed model and a metre-scale articulated movement study."""
import json
from math import acos, atan2, cos, pi, sin
from pathlib import Path
import struct
import subprocess
import tempfile
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
DOC = {"asset": {"version": "2.0", "generator": "Foundry field rig"},
       "nodes": [], "accessors": [], "bufferViews": [], "animations": []}
BIN = bytearray()


def accessor(data, kind, normalized=False, bounds=False):
    data = np.ascontiguousarray(data)
    assert np.isfinite(data).all()
    BIN.extend(bytes(-len(BIN) % 4))
    item = {"bufferView": len(DOC["bufferViews"]), "count": len(data),
            "componentType": {"float32": 5126, "uint8": 5121, "uint16": 5123}[str(data.dtype)],
            "type": kind}
    if normalized:
        item["normalized"] = True
    if bounds:
        item.update(min=data.min(axis=0).tolist(), max=data.max(axis=0).tolist())
    DOC["bufferViews"].append({"buffer": 0, "byteOffset": len(BIN), "byteLength": data.nbytes})
    BIN.extend(data.tobytes())
    DOC["accessors"].append(item)
    return len(DOC["accessors"])-1


joints = {}
offsets = []


def bone(name, at, parent=None):
    point = np.array(at) * .01
    link = point.copy()
    if parent:
        i = joints[parent]
        DOC["nodes"][i].setdefault("children", []).append(len(joints))
        link -= offsets[i]
    joints[name] = len(joints)
    DOC["nodes"].append({"name": name, "translation": link.tolist()})
    offsets.append(point)


bone("Root", [0,0,0])
bone("Pelvis", [0,83,0], "Root")
bone("Spine", [0,96,0], "Pelvis")
bone("Chest", [0,117,2], "Spine")
bone("Neck", [0,139,5], "Chest")
bone("Head", [0,147,6], "Neck")
for side, s in (("L", 1), ("R",-1)):
    bone("UpperArm"+side, [22*s,130,2], "Chest")
    bone("Elbow"+side, [26*s,103,-2], "UpperArm"+side)
    bone("Wrist"+side, [25*s,82,12], "Elbow"+side)
    bone("Thigh"+side, [10*s,83,0], "Pelvis")
    bone("Knee"+side, [12*s,45,0], "Thigh"+side)
    bone("Foot"+side, [13*s,12,0], "Knee"+side)


def part(v):
    # Rest-space selection is per garment island. Finger vertices never
    # acquire thigh weights where the hand passes a pocket.
    x,y,z = v.mean(axis=0)
    side = 'L' if y<0 else 'R'
    if z>53:
        return "head", side
    if abs(y)>22.7 or (abs(y)>19 and z>22):
        return "arm", side
    if z<-14:
        return "leg", side
    return "body", side


def bind(v,kind,side):
    # Smooth overlaps within a chain. No rigid gaps at knee or elbow.
    height = v[:,2]
    def smooth(low,high):
        t=np.clip((height-low)/(high-low),0,1)
        return t*t*(3-2*t)
    if kind=="leg":
        knee,hip,ankle=smooth(-53,-37),smooth(-14,-4),smooth(-81,-71)
        names=["Foot"+side,"Knee"+side,"Thigh"+side,"Pelvis"]
        weights=[1-ankle,ankle-knee,knee-hip,hip]
    elif kind=="arm":
        elbow,wrist,shoulder=smooth(5,20),smooth(-11,-5),smooth(36,52)
        names=["Wrist"+side,"Elbow"+side,"UpperArm"+side,"Chest"]
        weights=[1-wrist,wrist-elbow,elbow-shoulder,shoulder]
    elif kind=="head":
        a=smooth(51,58)
        names=["Head","Neck"]
        weights=[a,1-a]
    else:
        a,b,c=smooth(1,12),smooth(14,32),smooth(45,55)
        names=["Pelvis","Spine","Chest","Neck"]
        weights=[1-a,a-b,b-c,c]
    indices=np.zeros((len(v),4),dtype=np.uint8)
    w=np.zeros((len(v),4))
    indices[:,:len(names)]=[joints[n] for n in names]
    w[:,:len(names)]=np.array(weights).T
    assert np.min(w)>=0 and np.allclose(w.sum(axis=1),1)
    indices[w==0]=0
    return indices,w


def loft(n):
    faces=[]
    for a in range(n-24):
        b=a+1 if a%24!=23 else a-23
        faces.extend([[a,b,a+24],[b,b+24,a+24]])
    for k in range(1,23):
        faces.extend([[0,k+1,k],[n-24,n-24+k,n-23+k]])
    return np.asarray(faces)


def geometry():
    with tempfile.TemporaryDirectory() as d:
        exe=Path(d)/"model"
        subprocess.run(["g++","-std=c++17",ROOT/"tools/foundry_preview.cpp","-o",exe],check=True)
        lines=iter(subprocess.check_output([exe,"seized"],text=True).splitlines())
    pos,paint,ids,weights=[],[],[],[]
    faces=[[],[],[]]
    offset=0
    for line in lines:
        if not line.startswith(("I ","M ")):
            continue
        xyz,_,triangles=line[9:].partition("|")
        v=np.fromstring(xyz,sep=" ").reshape(-1,3)
        f=np.fromstring(triangles,sep=" ",dtype=int).reshape(-1,3) if triangles else loft(len(v))
        color=np.fromstring(next(lines)[2:],sep=" ").reshape(-1,4)
        assert len(color)==len(v)
        kind,side=part(v)
        i,w=bind(v,kind,side)
        if kind=="arm":
            v[:,1]+=np.sign(v[:,1].mean())*3.6*np.clip((30-v[:,2])/40,0,1)
        if kind=="leg":
            # Remove the static offset of the staggered inspection stance.
            v[:,0]-=np.sign(v[:,1].mean())*8*np.clip((-v[:,2]-6)/33,0,1)
        p=np.stack([-v[:,1],v[:,2]+90,v[:,0]],axis=1)/100
        pos.append(p)
        paint.append(np.round(np.clip(color[:,:3],0,1)*255))
        ids.append(i)
        weights.append(w)
        group=np.searchsorted([.36,.71],color[:,3].mean())
        faces[group].append(f[:,::-1]+offset)
        offset+=len(v)
    p=np.vstack(pos)
    assert len(p)<65536
    n=np.zeros_like(p)
    for subset in faces:
        f=np.vstack(subset)
        a,b,c=p[f].transpose(1,0,2)
        normal=np.cross(b-a,c-a)
        for column in f.T:
            np.add.at(n,column,normal)
    norm=np.linalg.norm(n,axis=1)
    n[norm<1.e-12]=[0,1,0]
    n/=np.linalg.norm(n,axis=1)[:,None]
    attr={"POSITION":accessor(p.astype('f'),"VEC3",bounds=True),
          "NORMAL":accessor(n.astype('f'),"VEC3"),
          "COLOR_0":accessor(np.column_stack((np.vstack(paint),np.full(len(p),255))).astype('uint8'),"VEC4",True),
          "JOINTS_0":accessor(np.vstack(ids),"VEC4"),
          "WEIGHTS_0":accessor(np.vstack(weights).astype('f'),"VEC4")}
    for a in attr.values():
        DOC["bufferViews"][DOC["accessors"][a]["bufferView"]]["target"]=34962
    DOC["materials"]=[{"name":key,"pbrMetallicRoughness":{"metallicFactor":0,"roughnessFactor":r}}
                      for key,r in (("Eye",.23),("Skin and hardware",.55),("Fabric",.81))]
    prim=[]
    for i,sub in enumerate(faces):
        ind=accessor(np.vstack(sub).astype('uint16').flatten(),"SCALAR")
        DOC["bufferViews"][DOC["accessors"][ind]["bufferView"]]["target"]=34963
        prim.append({"attributes":attr,"indices":ind,"material":i})
    DOC["meshes"]=[{"name":"Field","primitives":prim}]
    matrices=np.repeat(np.eye(4)[None,:,:],len(joints),axis=0)
    matrices[:,3,:3]=-np.array(offsets)
    DOC["skins"]=[{"skeleton":0,"joints":list(joints.values()),
                   "inverseBindMatrices":accessor(matrices.astype('f'),"MAT4")}]
    DOC["scenes"]=[{"nodes":[0,len(joints)]}]
    DOC["scene"]=0
    DOC["nodes"].append({"name":"Field study","mesh":0,"skin":0})


def rotation(angle,axis=0):
    q=[0,0,0,cos(angle/2)]
    q[axis]=sin(angle/2)
    return q


def pose(t,walking):
    wave=sin(2*pi*t)
    lower=(.028+.017*cos(4*pi*t)) if walking else .007
    values={"Pelvis": [0,.83-lower,0],
            "Spine":rotation(.095 if walking else .035+.016*wave),
            "Chest":rotation(.065*wave if walking else .014*wave,1),
            "Head":rotation(-.07 if walking else -.02-.018*wave)}
    for s,label in ((1,"L"),(-1,"R")):
        phase=(t+(0 if s==1 else .5))%1
        # A planted foot travels backwards at constant speed relative
        # to the hips. The swing uses a cubic return and a clearance arc.
        if phase<.5:
            distance=.21-.84*phase
            lift=0
        else:
            u=(phase-.5)*2
            distance=-.21+.42*(3*u*u-2*u*u*u)
            lift=.104*sin(pi*u)**2
        if not walking:
            lift=distance=0
        down=.71-lower-lift
        length=(down*down+distance*distance)**.5
        assert .05 < length <= .71001
        upper=-atan2(distance,down)-acos((.38**2+length**2-.33**2)/(.76*length))
        knee=pi-acos((.38**2+.33**2-length**2)/(2*.38*.33))
        values["Thigh"+label]=rotation(upper)
        values["Knee"+label]=rotation(knee)
        values["Foot"+label]=rotation(-upper-knee+.9*lift)
        values["UpperArm"+label]=rotation(.24*distance/.21 if walking else .025*wave*s)
        values["Elbow"+label]=rotation(-.12-.05*wave*s if walking else -.025)
    return values


def animate(name,seconds,walk):
    times=np.linspace(0,seconds,round(seconds*30)+1,dtype='f')
    keys=[pose(i/(len(times)-1),walk) for i in range(len(times))]
    anim={"name":name,"samplers":[],"channels":[]}
    time=accessor(times[:,None],"SCALAR",bounds=True)
    for node in keys[0]:
        data=np.array([k[node] for k in keys],dtype='f')
        assert np.allclose(data[0],data[-1])
        path="translation" if node=="Pelvis" else "rotation"
        anim["channels"].append({"sampler":len(anim["samplers"]),"target":{"node":joints[node],"path":path}})
        anim["samplers"].append({"input":time,"output":accessor(data,"VEC3" if path=="translation" else "VEC4")})
    DOC["animations"].append(anim)


if __name__=="__main__":
    geometry()
    animate("Walk in place",1.2,True)
    animate("Breathe",3.6,False)
    BIN.extend(bytes(-len(BIN)%4))
    DOC["buffers"]=[{"byteLength":len(BIN)}]
    raw=json.dumps(DOC,separators=(',',':')).encode()
    raw+=b' '*(-len(raw)%4)
    dest=ROOT/"assets/FieldStudy.glb"
    dest.write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(raw)+len(BIN),len(raw),b'JSON')+
                     raw+struct.pack('<I4s',len(BIN),b'BIN\x00')+BIN)
    print(dest,len(BIN))
