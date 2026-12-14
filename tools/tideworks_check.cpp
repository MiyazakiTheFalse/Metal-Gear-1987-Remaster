// Standalone validation of the exact tables consumed by the runtime.
#include "../unreal/MGRemaster/Source/MGRemaster/Private/TideworksArt.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/RescueRounds.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <queue>
#include <vector>
using namespace Tideworks;

bool Inside(int X,int Y,int x,int y,int w,int d)
{
    // Conservative square swept envelope. 35 cm radius plus 5 cm slack.
    return std::abs(X-x)*2 < w+80 && std::abs(Y-y)*2 < d+80;
}
bool Solid(int X,int Y,unsigned State,unsigned M=31)
{
    if (X<-1190 || X>5540 || std::abs(Y)>1140 || (X<1400 && std::abs(Y)>440)) return true;
    for(int x : {-300,470,1400})
        if (std::abs(X-x)<60 && (std::abs(Y)>105 || (x==-300 && !(M&4)) || (x==470 && !(M&16)))) return true;
    for(int x : {-900,110}) if(Inside(X,Y,x,240,180,90)) return true;
    for(auto r:Blocks) if(!(State&r.Gate)&&Inside(X,Y,r.X,r.Y,r.W,r.D)) return true;
    for(auto c:Controls) if(Inside(X,Y,c.X,c.Y,50,50)) return true;
    return false;
}
constexpr int W=341,H=117;
int Index(int x,int y){return (x+1200)/20+W*((y+1160)/20);}
auto Flood(unsigned R,unsigned M)
{
    std::vector<int> d(W*H,-1);
    std::queue<Point> q;
    q.push({-960,0}); d[Index(-960,0)]=0;
    while(!q.empty())
    {
        auto p=q.front(); q.pop();
        for(auto step : {Point{20,0},Point{-20,0},Point{0,20},Point{0,-20}})
        {
            int x=p.X+step.X, y=p.Y+step.Y;
            if(Solid(x,y,R,M)) continue;
            int& cell=d[Index(x,y)];
            if(cell>=0) continue;
            cell=d[Index(p.X,p.Y)]+20;
            q.push({x,y});
        }
    }
    return d;
}

int main(int argc,char**)
{
    if(argc>1)
    {
        for(auto r:Blocks) std::printf("B %d %d %d %d %d %u\n",r.X,r.Y,r.W,r.D,r.H,r.Gate);
        for(auto c:Controls) std::printf("C %d %d %d %u %u|%s|%s|%s\n",c.X,c.Y,c.Marks,c.Bit,c.Needs,c.Label,c.Result,c.Denied);
        return 0;
    }
    int boxes=0,lights=0;
    Foundry::Annex([&](Foundry::Finish,double,double,double,double w,double d,double h,auto...){assert(w>0&&d>0&&h>0);++boxes;},
        [&](auto...){++lights;});
    assert(lights>0);
    for(unsigned m:{3u,7u,15u,31u})
    {
        auto d=Flood(0,m);
        assert(d[Index(-400,0)]>=0);
        assert((d[Index(120,-120)]>=0)==bool(m&4));
        assert((d[Index(1600,0)]>=0)==bool(m&16));
        assert(d[Index(4200,0)]<0);
        auto a=Anchor(0,m);
        assert(!Solid(a.X,a.Y,0,m));
    }
    int states=0;
    for(unsigned r=0;r<256;++r)
    {
        if(!Valid(r)) continue;
        ++states;
        auto a=Anchor(r,31);
        assert(!Solid(a.X,a.Y,r));
        auto d=Flood(r,31);
        assert(d[Index(a.X,a.Y)]>=0);
        assert((d[Index(4200,0)]>=0)==bool(r&Open));
        for(auto b:Blocks) if(b.Gate)
            assert((d[Index(b.X,b.Y)]>=0)==bool(r&b.Gate));
        for(auto c:Controls)
        {
            if(!CanUse(r,c)) continue;
            assert(Valid(r|c.Bit));
            if(c.Bit) assert(!CanUse(r|c.Bit,c));
            // A straight unobstructed approach to within 110 cm on an axis.
            bool accessible=false;
            for(int y=c.Y/20*20-120;y<=c.Y+110;y+=20)
                for(int x=c.X/20*20-120;x<=c.X+110;x+=20)
                {
                    if(Solid(x,y,r) || d[Index(x,y)]<0) continue;
                    if(std::abs(x-c.X)>10 && std::abs(y-c.Y)>10) continue;
                    bool clear=true;
                    for(auto b:Blocks) if(!(b.Gate&r))
                        for(int j=0;j<=10;++j)
                            if(Inside(x+(c.X-x)*j/10,y+(c.Y-y)*j/10,b.X,b.Y,b.W-78,b.D-78)) clear=false;
                    accessible|=clear;
                }
            if(!accessible) std::fprintf(stderr,"unreachable %s flags %u\n",c.Label,r);
            assert(accessible);
        }
    }
    assert(Enter(0,1540)==Intake && Enter(Intake,4300)==Intake);
    assert(!Valid(Wheel|Intake) && !Valid(Override|Intake) && !Valid(Record|Intake));
    assert(!Solid(5180,800,Relay|Intake|Quay));
    // Both the first approach and the alternative tag pickup must be usable
    // before the pump hall. The seal is reachable from the first open room.
    assert(Flood(0,3)[Index(40,-280)]<0);
    assert(Flood(0,7)[Index(40,-280)]>=0);
    assert(Flood(0,15)[Index(940,100)]<0);
    assert(Flood(0,31)[Index(940,100)]>=0);
    assert(RescueRounds::CanReadSeal(7,false)&&!RescueRounds::CanReadSeal(7,true));
    assert(!RescueRounds::CanReadSeal(3,false)&&!RescueRounds::CanReadSeal(63,false));
    assert(RescueRounds::CanTakeTag(31,0)&&!RescueRounds::CanTakeTag(31,Tag));
    assert(!RescueRounds::CanTakeTag(15,0)&&!RescueRounds::CanTakeTag(63,0));
    int Samples=0;
    for(auto Round:RescueRounds::Rounds){
        double Period=0;
        for(int I=0;I<Round.Count;++I){
            const auto A=Round.Stops[I],B=Round.Stops[(I+1)%Round.Count];
            const double Seconds=std::hypot(A.X-B.X,A.Y-B.Y)/Round.Speed;
            Period+=Seconds+A.Pause;
            for(int Hz:{30,60,120}){
                const int N=int(std::ceil(Seconds*Hz));
                for(int T=0;T<=N;++T){
                    int X=A.X+(B.X-A.X)*T/N,Y=A.Y+(B.Y-A.Y)*T/N;
                    if(Solid(X,Y,0))std::fprintf(stderr,"round blocked %d %d\n",X,Y);
                    assert(!Solid(X,Y,0));
                    assert(X>=750);
                    for(auto Point:{Anchor(0,31),Anchor(Intake,31),Anchor(Relay|Intake,31),
                            Anchor(Vent|Intake,31),Anchor(Override|Intake|Tag,31),
                            Anchor(Wheel|Vent|Intake,31),Anchor(Quay|Relay|Intake,31),
                            Anchor(Record|Quay|Relay|Intake,31),Anchor(0,63)})
                        if(std::hypot(X-Point.X,Y-Point.Y)<=100){std::fprintf(stderr,"checkpoint %d %d near %d %d\n",Point.X,Point.Y,X,Y);assert(false);}
                    ++Samples;
                }
            }
        }
        std::printf("Round %d stops, %.1f seconds at clear walking speed\n",Round.Count,Period);
    }
    std::printf("%d patrol samples clear of fixtures and checkpoints\n",Samples);
    std::printf("%d valid states, %d fixed details, %d lights. Routes and anchors OK.\n",states,boxes,lights);
}
