"""Author two original, versioned industrial housing meshes in centimetres.

Deterministic triangulated OBJ; centred pivots, local UVs, flat panel normals
and small chamfers. No third-party geometry. Do not regenerate a released
version with different dimensions or detail: create a new version.
"""
from pathlib import Path
import math

ROOT = Path(__file__).resolve().parents[1]
NAMES = ("console_pedestal_v1", "console_head_v1")


class Mesh:
    def __init__(self):
        self.vertices, self.faces = [], []

    def point(self, p):
        self.vertices.append(tuple(p))
        return len(self.vertices) - 1

    def tri(self, a, b, c):
        self.faces.append((a, b, c))

    def quad(self, a, b, c, d):
        self.tri(a, b, c)
        self.tri(a, c, d)

    def rings(self, profiles):
        """Closed convex octagonal cross-sections, CCW from above."""
        rings = []
        for z, h, chamfer in profiles:
            r = h - chamfer
            rings.append([self.point((x, y, z)) for x, y in
                          ((h,r),(r,h),(-r,h),(-h,r),(-h,-r),(-r,-h),(r,-h),(h,-r))])
        for a, b in zip(rings, rings[1:]):
            for i in range(8):
                j=(i+1)%8
                self.quad(a[i],a[j],b[j],b[i])
        for i in range(1,7):
            self.tri(rings[0][0],rings[0][i+1],rings[0][i])
            self.tri(rings[-1][0],rings[-1][i],rings[-1][i+1])

    def fastener(self, axis, sign, plane, offset, z, radius=1.15):
        """Small convex, capped eight-sided captive fastener, inside envelope."""
        ring=[]
        for depth,r in ((plane-.35,radius),(plane+.35,radius*.8)):
            points=[]
            for i in range(8):
                a=2*math.pi*i/8
                # basis tangent cross vertical -> outward normal; sign controls
                # winding, so all fasteners have outward faces.
                tangent=offset+sign*r*math.cos(a)
                height=z+r*math.sin(a)
                p=(sign*depth,tangent,height) if axis==0 else (-tangent,sign*depth,height)
                points.append(self.point(p))
            ring.append(points)
        a,b=ring
        for i in range(8):
            j=(i+1)%8
            self.quad(a[i],a[j],b[j],b[i])
        for i in range(1,7):
            self.tri(a[0],a[i+1],a[i]);self.tri(b[0],b[i],b[i+1])

    def obj(self,name):
        lines=["# Original authored industrial mesh; centimetres, Z up, centred pivot",
               "o "+name]
        lines+=["v "+" ".join(f"{v:.6f}" for v in p) for p in self.vertices]
        indices=[]
        for a,b,c in self.faces:
            ps=[self.vertices[i] for i in (a,b,c)]
            u=[ps[1][i]-ps[0][i] for i in range(3)]
            v=[ps[2][i]-ps[0][i] for i in range(3)]
            n=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
            l=math.sqrt(sum(x*x for x in n))
            if l<1e-8:
                raise ValueError("Degenerate triangle")
            n=tuple(x/l for x in n)
            axis=max(range(3),key=lambda i:abs(n[i]))
            uv_axes=[i for i in range(3) if i!=axis]
            # 1 m tile; object-space UV sticks to moving actors.
            for p in ps:
                lines.append("vt %.6f %.6f" % (p[uv_axes[0]]*.01+.5,p[uv_axes[1]]*.01+.5))
            lines.append("vn "+" ".join(f"{x:.6f}" for x in n))
            f=len(indices)+1
            indices.append("f "+" ".join(f"{vi+1}/{3*(f-1)+j+1}/{f}" for j,vi in enumerate((a,b,c))))
        return "\n".join(lines+indices)+"\n"


def build():
    pedestal=Mesh()
    # Broad cast foot, pressed shaft, inset servicing seam and top collar.
    # Original envelope 50x50x124; major faces only 0.6 cm inset.
    pedestal.rings([(-62,23.6,1.9),(-60.8,25,2.3),(-56.2,25,2.3),(-55,24.4,2.1),
                    (-49,24.4,2.1),(-48.2,23.9,1.9),(-46.8,23.9,1.9),(-46,24.4,2.1),
                    (41,24.4,2.1),(42,23.9,1.9),(43.5,23.9,1.9),(44.5,24.4,2.1),
                    (53,24.4,2.1),(54.2,25,2.3),(60.8,25,2.3),(62,23.6,1.9)])
    head=Mesh()
    # Pressed steel housing with rolled rims and shallow service seam;
    # keep the central cue/indicator field entirely unchanged.
    head.rings([(-32.5,25.1,2.2),(-31,26.5,2.6),(-27,26.5,2.6),(-25.6,25.65,2.25),
                (-23,25.65,2.25),(-22,26.15,2.25),(-17,26.15,2.25),
                (-16,25.65,2.25),(16,25.65,2.25),(17,26.15,2.25),(22,26.15,2.25),
                (23,25.65,2.25),(25.6,25.65,2.25),(27,26.5,2.6),(31,26.5,2.6),(32.5,25.1,2.2)])
    for m,plane,zs in ((pedestal,24.4,(-37,-21)),(head,25.65,(-12,12))):
        for axis in (0,1):
            for sign in (-1,1):
                for offset in (-15,15):
                    for z in zs:
                        m.fastener(axis,sign,plane,offset,z)
    return dict(zip(NAMES,(pedestal.obj(NAMES[0]),head.obj(NAMES[1]))))


def write(root=ROOT):
    target=Path(root)/"assets/production_meshes"
    target.mkdir(parents=True,exist_ok=True)
    for name,data in build().items():
        (target/(name+".obj")).write_text(data,encoding="utf-8",newline="\n")


if __name__=="__main__":
    write()
