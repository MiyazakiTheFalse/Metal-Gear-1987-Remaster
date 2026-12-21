"""Original, centimetre-scale pressed profiles. Generate only unpublished versions.

All parts are closed, centred as one assembly, and share the existing local-UV
finish. Keep stripes, handles, light sources and state cues on the actor.
"""
from author_console_meshes import Mesh, ROOT


def press(m, profiles, axis=2, centre=(0, 0, 0)):
    """Sweep chamfered rectangles in a right-handed basis along X, Y or Z.

    Each section supplies its axial position, two half-widths and corner cut.
    """
    rings = []
    for depth, a, b, cut in profiles:
        assert 0 < cut < min(a, b)
        ring = []
        for u, v in ((a,b-cut), (a-cut,b), (cut-a,b), (-a,b-cut),
                     (-a,cut-b), (cut-a,-b), (a-cut,-b), (a,cut-b)):
            local = (depth, u, v)
            ring.append(m.point([c + local[(i-axis) % 3] for i, c in enumerate(centre)]))
        rings.append(ring)
    for low, high in zip(rings, rings[1:]):
        for i in range(8):
            j = (i+1) % 8
            m.quad(low[i], low[j], high[j], high[i])
    for i in range(1, 7):
        m.tri(rings[0][0], rings[0][i+1], rings[0][i])
        m.tri(rings[-1][0], rings[-1][i], rings[-1][i+1])


def rail(m, centre, size, cut):
    x, y, z = (v/2 for v in size)
    press(m, [(-z,x,y,cut), (z,x,y,cut)], centre=centre)


def shutter():
    m = Mesh()
    # The fold stands proud of the black backing plate on either approach.
    # Four pairs of rivets sit away from the outer amber edge markers.
    half = [(1.5,25.6), (3,26.5), (5.8,26.5), (7.2,25), (9.2,25), (10.2,26), (11.2,26), (12,24.6)]
    press(m, [(z,x,200,1.5) for z,x in [(-z,x) for z,x in reversed(half)] + half])
    for side in (-1, 1):
        for y in (-144, -55, 55, 144):
            m.fastener(0, side, 25.6, y, 0, 1.2)
    return m


def cover():
    m = Mesh()
    # Rolled top seam and three stiffeners within the exposed upper band.
    # The separate zinc skirt, cap, stencil and edge stripes retain their depth.
    # Only the rim meets the cap. Recess the face to avoid coplanar surfaces.
    press(m, [(z,v,v,cut) for z,v,cut in [
        (-100,106,6), (-96,110,7), (-87,110,7), (-84,107,6),
        (22,107,6), (25,110,7), (29,110,7), (32,107,6),
        (75,107,6), (78,109,6), (82,109,6), (83,107,6),
        (86,107,6), (88,110,7), (97,110,7), (100,106,5), (99,104,5)]])
    for side in (-1, 1):
        for k in (-1, 0, 1):
            rail(m, (side*108,k*43,53), (4,12,39), 1.6)
            rail(m, (k*43,side*108,53), (12,4,39), 1.6)
        for axis in (0, 1):
            for off in (-66, 66):
                m.fastener(axis, side, 107, off, 51, 2.1)
    return m


def freight():
    m = Mesh()
    # Captured lid, skirt and inset fork runners, with both strap lanes clear.
    press(m, [(-83,145,105,5), (-79,150,110,7), (-71,150,110,7),
              (-68,147,107,6), (56,147,107,6), (59,150,110,7),
              (64,150,110,7), (66,145,105,5), (69,145,105,5),
              (71,150,110,7), (84,150,110,7), (90,144,104,5)])
    for side in (-1, 1):
        rail(m, (side*116,0,-85), (35,202,10), 4)
        rail(m, (0,side*108,-6), (140,4,86), 1.6)
        for k in (-1, 1):
            rail(m, (side*148,k*47,-5), (4,12,118), 1.75)
            rail(m, (k*126,side*108,-5), (14,4,118), 1.75)
            m.fastener(0, side, 147, k*23, 41, 2)
            m.fastener(1, side, 107, k*80, 41, 2)
    return m


def fixture():
    m = Mesh()
    # The front faces -Y. A pressed reflector surrounds the old luminous strip.
    press(m, [(-2.3,9,64,2), (-2.3,10,65,2), (-3.5,11,66,3),
              (-3.5,13,79,3), (-3.2,14,80,4), (-1.6,14,80,4),
              (-.8,12,78,3), (2.6,12,78,3), (4,10.6,76,2)], axis=1)
    for side in (-1, 1):
        rail(m, (0,-2.9,side*9), (122,2.2,1.2), .4)
        for z in (-7, 7):
            m.fastener(1, -1, 3.5, side*72, z, 1.6)
    return m


def build():
    models = {"shutter_fold_v1": shutter(), "cover_baffle_v1": cover(),
              "freight_case_v1": freight(), "lamp_tray_v1": fixture()}
    return {name: mesh.obj(name) for name, mesh in models.items()}


if __name__ == "__main__":
    for name, obj in build().items():
        (ROOT/"assets/production_meshes"/(name+".obj")).write_text(obj, encoding="utf-8", newline="\n")
