"""Centimetre-scale wall plate, sealed pan head and turned lens barrel.

Original geometry for the two security stores. +X is the optical axis, Z is up.
The arm faces into the room independently of the moving weather hood. Every
body is centred separately for the existing single-slot OBJ import contract.
"""
from math import cos, sin, tau

from author_console_meshes import Mesh, ROOT
from author_industrial_meshes import press, rail


def turned(mesh, profiles, axis=2, sides=16):
    """Closed stepped circular profiles. A decreasing axial step recesses a face."""
    rings = []
    for depth, radius in profiles:
        ring = []
        for i in range(sides):
            angle = i * tau / sides
            p = depth, radius*cos(angle), radius*sin(angle)
            ring.append(mesh.point([p[(j-axis) % 3] for j in range(3)]))
        rings.append(ring)
    for lo, hi in zip(rings, rings[1:]):
        for i in range(sides):
            j = (i + 1) % sides
            mesh.quad(lo[i], lo[j], hi[j], hi[i])
    for i in range(1, sides-1):
        mesh.tri(rings[0][0], rings[0][i+1], rings[0][i])
        mesh.tri(rings[-1][0], rings[-1][i], rings[-1][i+1])


def mount():
    m = Mesh()
    # Author around the pan axis, then recentre. Back seats 0.5 cm into wall.
    press(m, [(-22.5,9.5,14,1.65), (-20.6,9.5,14,1.65),
              (-19.9,8.8,13.3,1.4)], axis=0, centre=(0,0,16))
    for y in (-6.8,6.8):
        for z in (5.8,26.2):
            m.fastener(0,1,-19.9,y,z,.9)
    press(m, [(-20.2,5.1,4.8,1.1), (-18.7,5.1,4.8,1.1),
              (-17.8,4.6,4.2,.9), (0,4.6,4.2,.9)], axis=0, centre=(0,0,19))
    press(m, [(-20,2,5,.55), (-17.5,2,5,.55), (-6,2,1,.4)],
          axis=0, centre=(0,0,12))
    turned(m, [(.25,4.4), (6,4.4), (6.4,6.2), (7,6.9), (8.7,6.9),
               (9,6.25), (10,6.25), (11,8.8), (12,9.5), (22.3,9.5),
               (23,9), (23.4,9.4), (24.5,9.4), (25.3,8.4), (25.3,7.2),
               (25,6.8)], sides=20)
    m.vertices = [(x+6.5,y,z-15.125) for x,y,z in m.vertices]
    return m


def head():
    m = Mesh()
    # Rolled rear cover, recessed joint, main case and stepped front gasket.
    press(m, [(-19,7.6,7.5,2.1), (-17.1,10.35,9.8,2.2), (-16.3,10.35,9.8,2.2),
              (-15.8,9.8,9.25,1.9), (-15.1,9.8,9.25,1.9), (-14.6,10.35,9.8,2),
              (10.8,10.35,9.8,2), (11.3,10.9,10.5,2.1), (12.9,10.9,10.5,2.1),
              (13.5,10.3,9.8,2), (15,10.3,9.8,2), (15.5,10.9,10.5,1.8),
              (16.5,10.9,10.5,1.8), (17.1,10.3,9.9,1.6),
              (17.1,9.7,9.3,1.4), (16.8,9.4,9,1.2)], axis=0, centre=(0,0,-.5))
    press(m, [(-16.6,10.6,.8,.4), (-15.6,11.5,1,.55), (18.4,11.5,1,.55),
              (19,11,.65,.25)], axis=0, centre=(0,0,10))
    for side in (-1,1):
        rail(m,(1.5,side*10.95,7.5),(34,1.1,4.1),.35)
        louvre = [(10.1,.65,4,.28), (11.1,.65,4,.28), (11.45,.38,3.7,.2)]
        if side < 0:
            louvre = [(-depth,a,b,cut) for depth,a,b,cut in reversed(louvre)]
        for z in (-3.25,-.85,1.55):
            press(m, louvre, axis=1, centre=(-8.25,0,z))
        for x in (-13.35,8.6):
            for z in (-6.6,3.85):
                m.fastener(1,side,10.35,-x,z,.63)
        for z in (-5.2,6.1):
            m.fastener(0,1,16.8,side*8.2,z,.61)
    return m


def lens():
    m = Mesh()
    # Two grip rings, a narrow front lip and a recessed convex optical face.
    turned(m, [(-3.25,7.2), (-2.1,7.2), (-1.65,6.5), (-1.5,6.5),
               (-1.2,6.95), (-.05,6.95), (.2,6.5), (.65,6.5),
               (.95,6.85), (2.9,6.85), (3.25,6.45), (3.25,5.85),
               (2.9,5.45), (1.35,5.45), (1.35,4.85), (1.05,4.6),
               (.8,4.6), (1.58,3.3), (2,1.9), (2.1,.88)], axis=0,sides=24)
    return m


def build():
    models = {'camera_mount_v1':mount(), 'camera_hood_v1':head(), 'camera_optic_v1':lens()}
    return {name:mesh.obj(name) for name,mesh in models.items()}


if __name__ == '__main__':
    for name, obj in build().items():
        (ROOT/'assets/production_meshes'/(name+'.obj')).write_text(obj,encoding='utf-8',newline='\n')
