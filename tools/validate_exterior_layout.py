"""Static coast-to-yard route checks; not Unreal collision or dynamic stealth proof."""
from pathlib import Path
from collections import deque
import re

ROOT=Path(__file__).resolve().parents[1]
PUBLIC=ROOT/"unreal/MGRemaster/Source/MGRemaster/Public"
def blocks(name):
    src=(PUBLIC/name).read_text(encoding="utf-8").split("Blocks[]={")[1].split("};")[0]
    return [tuple(map(int,m[:4])) for m in re.findall(r"\{(-?\d+),(-?\d+),(\d+),(\d+),(\d+)\}",src)]
R,D=42,25
B=blocks("MGExteriorRules.h")+blocks("MGOpeningRules.h")
CABS=[(-11840,650,180,260),(-10440,650,180,260)]
PICKUPS=[(-8650,-560,70,70),(-7800,550,70,70),(-8800,650,70,70),(-8450,650,70,70),(-8100,650,70,70),(-10200,650,70,70)]
def wet(x,y):return -11000<x<-9700 and -900<y<100
def flood(start,obs,dry=False):
    def legal(p):
        x,y=p
        return (-12100+R<=x<=-7200-R and -1000+R<=y<=1000-R
                and not(dry and wet(x,y))
                and not any(abs(x-a)<w/2+R and abs(y-b)<h/2+R for a,b,w,h in obs))
    assert legal(start)
    q=deque([start]);seen={start}
    while q:
        x,y=q.popleft()
        for p in ((x+D,y),(x-D,y),(x,y+D),(x,y-D)):
            if p not in seen and legal(p):seen.add(p);q.append(p)
    return seen
def near(s,x,y):
    return any((a-x)**2+(b-y)**2<=175**2 for a,b in s)
def main():
    for owned in (False,True):
        obs=B+CABS+PICKUPS+([] if owned else [(-11450,650,70,70)])
        for dry in (True,False):
            s=flood((-11800,0),obs,dry)
            assert all(near(s,x,y) for x,y in ((-9300,0),(-8650,-560),(-7800,550),(-10200,650)))
            if not owned:assert near(s,-11450,650)
            assert all(p in s for p in ((-10050,625),(-9700,650),(-10050,425)))
            if not dry:assert (-10350,-400) in s
            print("Waders owned:",owned,"dry only:",dry,"reachable cells:",len(s))
    print("Four coast-to-yard clearance scenarios passed; actual engine testing pending.")
if __name__=="__main__":main()
