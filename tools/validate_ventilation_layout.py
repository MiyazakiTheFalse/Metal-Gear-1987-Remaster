"""Conservative static 2D regression for the actual opening/ventilation blockout.
Not a UE navmesh, actual line-of-sight, guard, camera or animation test."""
import re
from collections import deque
from pathlib import Path

ROOT=Path(__file__).resolve().parents[1]
HEADERS=ROOT/"unreal/MGRemaster/Source/MGRemaster/Public"
def blocks(path):
    src=(HEADERS/path).read_text().split("Blocks[]={")[1].split("};")[0]
    return [tuple(map(int,m))[:4] for m in re.findall(r"\{(-?\d+),(-?\d+),(\d+),(\d+),(\d+)\}",src)]
B=blocks("MGOpeningRules.h")+blocks("MGVentilationRules.h")
# Conservative: all optional prisoner colliders remain even if resolved.
items=[(-8650,-560,70,70,2),(-7800,550,70,70,4),(-8800,650,70,70,16),
       (-6080,-590,70,70,8),(-6100,650,50,50,32),(-4200,0,70,70,0),
       (-8450,650,70,70,0),(-6980,-650,70,70,64),(-5680,-1160,70,70,0),
       (-6200,-1960,70,70,256)]
prisoners=[(-8100,650,70,70),(-6500,-720,70,70),(-4450,720,70,70)]
R=42;D=25
points={(x,y) for x in range(-9600,-3599,D) for y in range(-2200,1001,D)
        if (-9600+R<=x<=-3600-R and -1000<=y<=1000-R)
        or (-7100+R<=x<=-5300-R and -2200+R<=y<=-1000)}
def flood(start,obs,mode="all"):
    def legal(p):
        x,y=p
        if p not in points or (mode=="clean" and y<-1340) or (mode.startswith("wing") and y>-1000) or (mode=="wingclean" and y<-1340):return False
        return not any(abs(x-a)<w/2+R and abs(y-b)<h/2+R for a,b,w,h in obs)
    assert legal(start),start
    seen={start};q=deque([start])
    while q:
        x,y=q.popleft()
        for p in ((x+D,y),(x-D,y),(x,y+D),(x,y-D)):
            if p not in seen and legal(p):seen.add(p);q.append(p)
    return seen
def near(s,x,y,r=175):return any((a-x)**2+(b-y)**2<=r*r for a,b in s)
def main():
    count=0
    for mask in range(512):
        if (mask&~1 and not mask&1) or (mask&488 and mask&6!=6):continue
        count+=1
        g1=mask&6==6;g2=bool(mask&8)
        obs=B+prisoners+[a[:4] for a in items if not a[4] or not mask&a[4]]
        if not g1:obs+=[(-7200,0,48,400)]
        if not g2:obs+=[(-5200,0,48,400)]
        reached=flood((-9300,0),obs,"clean")
        assert any(x>-7200 for x,y in reached)==g1,(mask,"gate1")
        assert any(x>-5200 for x,y in reached)==g2,(mask,"gate2")
        if not mask&2:assert near(reached,-8650,-560)
        if not mask&4:assert near(reached,-7800,550)
        if g1:
            if not mask&8:assert near(reached,-6080,-590)
            if not mask&64:assert near(reached,-6980,-650)
            assert near(reached,-5680,-1160)
            wing=flood((-6700,-1200),obs,"wing")
            assert (-5850,-1200) in wing
            assert (-5850,-1200) not in flood((-6700,-1200),obs,"wingclean")
            if not mask&256:assert near(wing,-6200,-1960)
        if g2:assert near(reached,-4200,0)
    assert count==71
    print(f"{count} legal opening states: static clearance, gates, hazard-free main route and two airlocks passed. Not UE tested.")
if __name__=="__main__":main()
