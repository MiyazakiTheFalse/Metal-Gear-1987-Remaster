"""Source contract and Unreal import for original versioned industrial meshes."""
import hashlib
import json
import math
from pathlib import Path
from collections import Counter

ROOT=Path(__file__).resolve().parents[1]
LEDGER="data/production_mesh_sources.json"
SOURCE="assets/production_meshes"
TOLERANCE_CM=.25


def inspect_obj(path):
    vertices=[];uvs=[];normals=[];faces=[]
    for line in path.read_text(encoding="utf-8").splitlines():
        words=line.split()
        if not words:continue
        kind,*values=words
        if kind in ("v","vt","vn"):
            n=2 if kind=="vt" else 3
            row=tuple(float(x) for x in values)
            if len(row)!=n or not all(math.isfinite(x) for x in row):
                raise ValueError("Invalid mesh coordinate: "+str(path))
            {"v":vertices,"vt":uvs,"vn":normals}[kind].append(row)
        elif kind=="f":
            face=[tuple(int(x) for x in p.split("/")) for p in values]
            if len(face)!=3 or any(len(p)!=3 for p in face):
                raise ValueError("Expected triangulated UV/normal faces")
            faces.append(face)
    if not vertices or not faces or not uvs or not normals:
        raise ValueError("Empty mesh or absent UV/normal data")
    directed=Counter()
    for face in faces:
        for p in face:
            if not all(1<=idx<=n for idx,n in zip(p,(len(vertices),len(uvs),len(normals)))):
                raise ValueError("Mesh index out of range")
        r,s,t=[uvs[p[1]-1] for p in face]
        if abs((s[0]-r[0])*(t[1]-r[1])-(s[1]-r[1])*(t[0]-r[0]))<1e-12:
            raise ValueError("Collapsed UV triangle")
        ids=[p[0] for p in face]
        if len(set(ids))!=3:raise ValueError("Degenerate face")
        a,b,c=[vertices[i-1] for i in ids]
        u=[b[i]-a[i] for i in range(3)];v=[c[i]-a[i] for i in range(3)]
        n=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
        length=math.sqrt(sum(x*x for x in n))
        if length<1e-6:raise ValueError("Zero-area triangle")
        for p in face:
            normal=normals[p[2]-1]
            if abs(sum(x*x for x in normal)-1)>1e-4 or sum(x*y for x,y in zip(normal,n))/length<.999:
                raise ValueError("Wrong face normal/winding")
        for x,y in zip(ids,ids[1:]+ids[:1]):directed[x,y]+=1
    if any(count!=1 or directed[y,x]!=1 for (x,y),count in directed.items()):
        raise ValueError("Open or inconsistent mesh shell")
    if len({i for i,j in directed})!=len(vertices):
        raise ValueError("Unused vertex affects mesh bounds")
    return {"min":[min(p[i] for p in vertices) for i in range(3)],
            "max":[max(p[i] for p in vertices) for i in range(3)],
            "triangles":len(faces)}


def validate_sources(root=ROOT,selection=None):
    root=Path(root)
    data=json.loads((root/LEDGER).read_text(encoding="utf-8"))
    if data.get("schema")!=1 or not data.get("provenance"):raise ValueError("Mesh provenance missing")
    rows=data["assets"];seen=set();result=[]
    for row in rows:
        name=row["id"];package="/Game/Foundry/"+name
        if not name.isidentifier() or package!=row["package"] or name in seen or row["module"]!="production_mesh":
            raise ValueError("Invalid production mesh ID/package/module")
        seen.add(name)
        source=root/SOURCE/(name+".obj")
        if hashlib.sha256(source.read_bytes()).hexdigest()!=row["sha256"]:
            raise ValueError("Versioned production mesh hash differs: "+name)
        observed=inspect_obj(source)
        if observed!=row["geometry"] or not 100<=observed["triangles"]<=1000:
            raise ValueError("Geometry budget or centred bounds changed: "+name)
        if any(abs(a+b)>1e-6 for a,b in zip(observed["min"],observed["max"])):
            raise ValueError("Mesh pivot must stay centred: "+name)
        result.append((row,source))
    if selection is not None:
        required={r["package"] for r in selection["required"] if r["module"]=="production_mesh"}
        if required and required!={row["package"] for row,_ in result}:
            raise ValueError("Production mesh module does not close native manifest")
    return result


def import_module(root,selection):
    import unreal
    assets=unreal.EditorAssetLibrary
    assets.make_directory("/Game/Foundry")
    for row,source in validate_sources(root,selection):
        package=row["package"]
        if not assets.does_asset_exist(package):
            task=unreal.AssetImportTask()
            task.filename=str(source)
            task.destination_path="/Game/Foundry"
            task.destination_name=row["id"]
            task.automated=True;task.replace_existing=False;task.save=True
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        mesh=assets.load_asset(package)
        if not isinstance(mesh,unreal.StaticMesh):raise RuntimeError("Missing StaticMesh: "+package)
        if len(mesh.get_editor_property("static_materials"))!=1:
            raise RuntimeError("Expected one material slot: "+package)
        bounds=mesh.get_bounding_box()
        for key,p in (("min",bounds.min),("max",bounds.max)):
            if any(abs(a-b)>TOLERANCE_CM for a,b in zip((p.x,p.y,p.z),row["geometry"][key])):
                raise RuntimeError("Imported bounds or pivot changed: "+package)
        unreal.log("Production mesh verified: "+package)
