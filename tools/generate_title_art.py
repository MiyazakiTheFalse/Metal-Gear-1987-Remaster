"""Original title illustration and custom geometric lettering, reproducible without third-party assets.

Rasterisation is intentionally dependency-free, including on Unreal's editor Python.
All coordinates are authored in a 1000-square art space. No existing game art,
font, logo or photographic asset is sampled. Output is an original lookdev asset,
not a native capture or final character rig.
"""
import math
import random
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build/title_art"
ASSETS = {"outer_heaven_hero": (1600,1600), "intrude_wordmark": (1600,320),
          "outer_heaven_depth_far": (1600,1600), "outer_heaven_depth_near": (1600,1600)}

class Canvas:
    def __init__(self, w, h, color=(0,0,0,0)):
        self.w,self.h=w,h
        self.data=bytearray(bytes(color)*(w*h))
    def span(self,y,x0,x1,c):
        if y<0 or y>=self.h:return
        a=max(0,int(math.ceil(x0)));b=min(self.w,int(math.ceil(x1)))
        if b>a:self.data[(y*self.w+a)*4:(y*self.w+b)*4]=bytes(c)*(b-a)
    def poly(self, points, c):
        points=[(x*self.w/1000,y*self.h/1000) for x,y in points]
        low=max(0,int(min(y for x,y in points)));high=min(self.h,math.ceil(max(y for x,y in points)))
        edges=list(zip(points,points[1:]+points[:1]))
        for y in range(low,high):
            sy=y+.5
            xs=sorted(a[0]+(sy-a[1])*(b[0]-a[0])/(b[1]-a[1]) for a,b in edges
                      if min(a[1],b[1])<=sy<max(a[1],b[1]))
            for i in range(0,len(xs)-1,2):self.span(y,xs[i],xs[i+1],c)
    def rect(self,x,y,w,h,c):
        self.poly([(x,y),(x+w,y),(x+w,y+h),(x,y+h)],c)
    def line(self,a,b,width,c):
        dx,dy=b[0]-a[0],b[1]-a[1];n=math.hypot(dx,dy)
        if n==0:return
        u,v=-dy*width/(2*n),dx*width/(2*n)
        self.poly([(a[0]+u,a[1]+v),(b[0]+u,b[1]+v),(b[0]-u,b[1]-v),(a[0]-u,a[1]-v)],c)
    def save(self,path):
        def chunk(tag,data):
            return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data)&0xffffffff)
        stride=self.w*4
        raw=b"".join(b"\0"+self.data[y*stride:(y+1)*stride] for y in range(self.h))
        path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",self.w,self.h,8,6,0,0,0))
                         +chunk(b"IDAT",zlib.compress(raw,6))+chunk(b"IEND",b""))

def rgb(r,g,b):return (r,g,b,255)

def hero(w,h,layer="flat"):
    if layer not in ("flat","far","near"):
        raise ValueError("Unknown depth layer")
    a=Canvas(w,h)
    rng=random.Random(1995)
    # Cold maritime sky with graded depth and off-axis light. Continuous tones,
    # no checkerboard texture or stock photographic assets.
    for y in range(h):
        t=y/(h-1)
        base=(12+int(52*t),28+int(58*t),32+int(44*t))
        a.span(y,0,w,rgb(*base))
    # Layered ridge silhouettes, progressively lower contrast at distance.
    for pts,col in [
        ([(0,448),(75,426),(165,448),(237,402),(305,409),(405,362),(468,381),(542,355),(610,409),(689,391),(800,435),(880,411),(1000,443)],rgb(50,70,67)),
        ([(0,514),(112,470),(190,486),(280,435),(390,450),(486,423),(571,480),(677,445),(790,471),(870,445),(1000,487)],rgb(33,52,51)),
        ([(0,602),(100,571),(207,584),(298,536),(362,550),(477,507),(597,534),(721,515),(820,560),(1000,523)],rgb(19,35,36))]:
        a.poly(pts+[(1000,1000),(0,1000)],col)
    # Sea and reflections, individual narrow marks support perspective.
    a.poly([(0,674),(1000,588),(1000,1000),(0,1000)],rgb(24,42,44))
    for i in range(95):
        y=rng.uniform(673,950);x=rng.uniform(0,1000);length=rng.uniform(12,70)*(y-610)/300
        a.line((x,y),(min(1000,x+length),y-2),rng.uniform(.6,2),rgb(35+rng.randrange(9),53+rng.randrange(9),54+rng.randrange(8)))
    # Elevated fortress: directional planes, buttresses, roofs and antenna.
    a.poly([(330,625),(424,551),(870,526),(1000,574),(1000,648),(416,719)],rgb(13,25,27))
    a.poly([(400,565),(448,525),(448,412),(521,380),(521,484),(610,465),(610,330),(694,296),(694,465),(771,435),(821,474),(871,449),(943,486),(943,596),(400,653)],rgb(22,38,39))
    a.poly([(610,330),(694,296),(743,329),(743,468),(694,465),(694,296)],rgb(42,57,54))
    a.poly([(448,412),(521,380),(568,406),(568,506),(521,484),(521,380)],rgb(40,55,52))
    a.poly([(694,465),(743,468),(821,474),(943,486),(943,596),(694,631)],rgb(30,44,44))
    a.poly([(590,322),(694,280),(760,321),(743,329),(694,296),(610,330)],rgb(13,25,27))
    a.rect(682,209,8,78,rgb(18,33,34));a.line((686,209),(647,239),4,rgb(20,35,35))
    a.line((686,209),(724,237),4,rgb(20,35,35));a.line((643,239),(727,239),3,rgb(22,39,38))
    for x in [455,493,548,591,642,683,735,789,849,899]:
        a.poly([(x,530),(x+9,529),(x+9,609),(x,611)],rgb(16,29,30))
        a.rect(x+13,545,10,4,rgb(164,120,62))
    for x in [638,663,708,727]:
        a.rect(x,358,9,19,rgb(98,105,76))
        a.rect(x,358,9,3,rgb(171,150,94))
    for y in [474,504,569,606]:
        a.line((408,y+30),(943,y-11),2,rgb(55,67,59))
    # Independent depth planes reuse the same original composition. No weather
    # strokes on the near plane: they would move with the operative.
    if layer == "far":
        return a
    if layer == "near":
        a=Canvas(w,h)
    # Foreground cliff and lone operative in an authored, non-copied pose.
    a.poly([(0,790),(86,758),(156,770),(218,737),(310,745),(374,716),(442,742),(529,717),(590,753),(1000,793),(1000,1000),(0,1000)],rgb(11,21,23))
    a.poly([(0,822),(122,797),(219,814),(327,767),(422,786),(571,756),(715,817),(1000,846),(1000,1000),(0,1000)],rgb(7,15,18))
    # Back-facing human silhouette, backpack, headband and angular cloth folds.
    # The shape reads at distance without a fabricated portrait/finished rig.
    a.poly([(185,374),(202,348),(240,340),(263,354),(276,388),(265,421),(246,439),(207,435),(186,410)],rgb(10,20,21))
    a.poly([(202,350),(238,343),(261,358),(267,378),(240,364),(208,371),(190,388)],rgb(50,63,57))
    a.poly([(190,389),(267,380),(271,392),(192,402)],rgb(94,105,80))
    a.poly([(192,398),(158,409),(126,402),(104,417),(158,421),(198,410)],rgb(51,70,63))
    a.poly([(212,430),(173,444),(143,474),(122,566),(146,612),(162,597),(172,532),(165,650),(186,711),(169,835),(201,880),(238,872),(244,730),(261,870),(300,875),(319,832),(293,690),(307,633),(298,508),(278,459),(247,430)],rgb(13,24,25))
    a.poly([(206,441),(178,458),(163,498),(176,622),(201,652),(251,643),(274,600),(267,476),(241,441)],rgb(34,48,44))
    a.poly([(181,472),(209,456),(247,469),(258,551),(239,598),(192,590),(177,544)],rgb(21,34,34))
    a.poly([(187,476),(211,466),(239,480),(246,531),(199,524)],rgb(48,59,52))
    a.line((174,502),(194,616),8,rgb(61,73,62));a.line((256,489),(240,615),8,rgb(54,65,57))
    a.poly([(184,645),(215,663),(241,729),(230,854),(202,865),(185,828)],rgb(25,37,35))
    a.poly([(250,659),(287,644),(295,711),(308,827),(294,865),(266,856)],rgb(22,35,34))
    a.line((155,477),(137,563),4,rgb(76,90,77));a.line((281,469),(295,558),3,rgb(60,74,65))
    a.line((194,355),(183,378),3,rgb(112,124,100));a.line((200,436),(174,448),3,rgb(87,100,87))
    # Weather marks and sparse near foliage. Subtle texture, not noise masking UI.
    for i in range(135):
        x=rng.uniform(0,1000);y=rng.uniform(0,820);l=rng.uniform(5,24)
        if layer == "flat":
            a.line((x,y),(x-4,y+l),.7,rgb(49,68,67))
    for i in range(65):
        x=rng.uniform(0,1000);y=rng.uniform(875,1010);l=rng.uniform(8,40)
        a.line((x,y),(x+rng.uniform(-11,11),y-l),rng.uniform(1,3),rgb(24,39,36))
    return a

# Custom geometric stroke alphabet: original straight, chamfered industrial
# forms, not a font file or a reproduction of the franchise logo.
GLYPHS={
 "M":[[(0,100),(0,0),(25,40),(50,0),(50,100)]],
 "E":[[(50,0),(0,0),(0,100),(50,100)],[(0,50),(42,50)]],
 "T":[[(0,0),(50,0)],[(25,0),(25,100)]],
 "A":[[(0,100),(10,0),(40,0),(50,100)],[(5,60),(45,60)]],
 "L":[[(0,0),(0,100),(50,100)]],
 "G":[[(50,0),(10,0),(0,15),(0,85),(10,100),(50,100),(50,55),(28,55)]],
 "R":[[(0,100),(0,0),(41,0),(50,13),(50,41),(40,50),(0,50)],[(26,50),(53,100)]],
}
def wordmark(w,h):
    a=Canvas(w,h)
    ink=rgb(230,229,211)
    x=42
    for ch in "METAL GEAR":
        if ch==" ":x+=35;continue
        for path in GLYPHS[ch]:
            for p,q in zip(path,path[1:]):
                def transform(v):return (x+v[0]*1.50+(100-v[1])*.10,170+v[1]*5.2)
                # In 5:1 image space, x/y stroke scale must differ to
                # produce a visually equal width. Authored quadrilateral.
                px,py=transform(p);qx,qy=transform(q)
                dx,dy=qx-px,(qy-py)/5
                n=math.hypot(dx,dy)
                if n:
                    u,v=-dy*6/n,dx*30/n
                    a.poly([(px+u,py+v),(qx+u,qy+v),(qx-u,qy-v),(px-u,py-v)],ink)
        x+=98
    a.rect(42,805,865,12,rgb(151,172,145))
    a.rect(42,805,185,12,rgb(196,140,71))
    return a

def build(output=OUT):
    output=Path(output);output.mkdir(parents=True,exist_ok=True)
    for name,fn in (("outer_heaven_hero",hero),("intrude_wordmark",wordmark),
                    ("outer_heaven_depth_far",lambda w,h:hero(w,h,"far")),
                    ("outer_heaven_depth_near",lambda w,h:hero(w,h,"near"))):
        fn(*ASSETS[name]).save(output/(name+".png"))
    return [output/(name+".png") for name in ASSETS]

if __name__=="__main__":
    build()
