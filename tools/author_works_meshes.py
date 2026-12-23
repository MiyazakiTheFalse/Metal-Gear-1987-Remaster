"""Centred, local-UV door and locker profiles for the original service areas.

Rebuild only unpublished geometry. Existing versions are checked byte for byte.
The actor owns all handles, paint and state cues.
"""
from author_console_meshes import Mesh, ROOT
from author_industrial_meshes import press, rail


def works_leaf():
    m = Mesh()
    # Continuous two-sided rolling profile. The high lands carry the
    # separate zinc battens. The narrow recessed bends catch grazing light.
    sections = [(-190, 22, 138, 2)]
    for crease in range(-1625, 1626, 250):
        z = crease / 10
        sections.extend([(z-4.2,23.4,140,2.5), (z-1.6,20.4,140,2.5),
                         (z+1.6,20.4,140,2.5), (z+4.2,23.4,140,2.5)])
    sections.append((190,22,138,2))
    press(m, sections)
    # Retaining lip on the two exposed ends below the first and above
    # the last zinc batten. End faces meet the original 48 cm envelope.
    for z in [-184,184]:
        rail(m,(0,0,z),(48,241,5.5),1.6)
    return m


def carcass(width,depth,height):
    """Folded outer case with recessed plinth and stepped cap."""
    m = Mesh()
    x,y,z = width/2,depth/2,height/2
    press(m,[(-z,x-1.5,y-1.5,1.6), (-z+1,x,y,2.0), (-z+3,x,y,2.0),
             (-z+4,x-1.7,y-1.65,1.4), (-z+8,x-1.7,y-1.65,1.4),
             (-z+9.5,x-.6,y-.3,1.5), (z-8,x-.6,y-.3,1.5),
             (z-6.8,x-1.3,y-.95,1.4), (z-5.4,x-1.3,y-.95,1.4),
             (z-4.8,x,y,2.0), (z-1,x,y,2.0), (z,x-1.1,y-1.1,1.6)])
    return m


def crew():
    m = carcass(110,180,196)
    # Long pressed ribs and bolts on the sides face either entry door.
    for side in (-1,1):
        for y in (-73,73):
            press(m,[(-82,1.3,2,1), (-78,1.9,3,1), (77,1.9,3,1), (81,1.3,2,1)],
                  centre=(side*53.1,y,0))
        for y in (-60,60):
            for z in (-72,72):
                m.fastener(0,side,54.4,y,z,1.5)
        for z in (-24,-15,-6,3,12,21):
            rail(m,(side*54,0,z),(2,64,3.1),.85)
    return m


def stores():
    m = carcass(180,70,120)
    # Raised dividers on each face. The field code owns the vents,
    # end bands, permanent marker and removable paper.
    for side in (-1,1):
        for x in (-76,-37,37,76):
            rail(m,(x,side*34,0),(1.9,2,94),.6)
        for x in (-68,-30,30,68):
            for z in (-38,42):
                m.fastener(1,side,34.55,x,z,1.3)
    return m


def shift():
    m = carcass(69,30,196)
    # The existing six banked leaves sit in front of these jambs.
    for side in (-1,1):
        rail(m,(side*32,13.85,0),(5,1.9,177),.65)
        for z in (-69,-17,40,69):
            m.fastener(1,1,14.65,side*33,z,.87)
        for z in (-44,-39,-34,-29,-24):
            rail(m,(side*33.7,0,z),(1.6,16,2),.55)
    return m


def build():
    meshes = {'works_shutter_v1':works_leaf(), 'crew_cabinet_v1':crew(),
              'stores_bin_v1':stores(), 'shift_locker_v1':shift()}
    return {name:m.obj(name) for name,m in meshes.items()}


if __name__ == '__main__':
    folder = ROOT / 'assets/production_meshes'
    for name, content in build().items():
        dest = folder / (name+'.obj')
        if dest.exists() and dest.read_bytes() != content.encode('ascii'):
            raise SystemExit('Refusing to replace a different mesh at '+str(dest))
        dest.write_bytes(content.encode('ascii'))
