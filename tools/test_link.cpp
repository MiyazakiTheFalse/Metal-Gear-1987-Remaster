#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightGait.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightLink.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundrySuit.h"
#include <cassert>
#include <cstdio>
#include <queue>
#include <set>
#include <utility>
using namespace Freight;
using Cell=std::pair<int,int>;
struct Geometry{
    int Counts[Foundry::RegionCount]={},Current=0;
    void Region(Foundry::BodyRegion V){Current=V;}
    void Start(Foundry::Finish){}
    void Add(Foundry::Point P){assert(std::isfinite(P.X+P.Y+P.Z));++Counts[Current];}
    void End(){}
    void BeginIndexed(Foundry::Finish){}
    void Triangle(int,int,int){}
    void EndIndexed(){}
};
bool Solid(int X,int Y,unsigned Bits,bool Up){
    if(X<1460||std::abs(Y)>1140||X>6300)return true;
    if(X>=5540 && (!Up||std::abs(Y-800)>Width/2-40))return true;
    for(auto B:Tideworks::Blocks){
        if(Omit(B)||(Bits&B.Gate))continue;
        if(2*std::abs(X-B.X)<B.W+80&&2*std::abs(Y-B.Y)<B.D+80)return true;
    }
    for(int I=0;I<PanelCount;++I){
        auto P=Panel(I);
        if(std::abs(X-P.X)<65&&std::abs(Y-P.Y)<65)return true;
    }
    return false;
}
std::set<Cell> Flood(unsigned Bits,bool Up){
    std::queue<Cell> Q;
    Q.emplace(1600,0);
    std::set<Cell> Seen;
    while(!Q.empty()){
        const auto C=Q.front();Q.pop();
        if(!Seen.insert(C).second)continue;
        for(auto D:{Cell{20,0},{-20,0},{0,20},{0,-20}}){
            int X=C.first+D.first,Y=C.second+D.second;
            if(!Solid(X,Y,Bits,Up))Q.emplace(X,Y);
        }
    }
    return Seen;
}
void Reach(Link& L,int I){
    const auto P=Panel(I);
    const auto Cells=Flood(L.Flags,false);
    assert(!Cells.count({6300,800}));
    bool Found=false;
    for(auto C:Cells){
        if(std::hypot(C.first-P.X,C.second-P.Y)>145)continue;
        if(std::abs(C.first-P.X)>10&&std::abs(C.second-P.Y)>10)continue;
        Found=true;break;
    }
    assert(Found);
    assert(L.Use(I));
}
void Route(int Lane,bool Read){
    Link L;
    assert(!L.Use(5)&&!L.Use(6)&&!L.Use(3)&&!L.Use(4)&&!L.Signal());
    assert(!Flood(L.Flags,false).count({4200,0}));
    if(Lane==0)Reach(L,1);
    if(Lane==1){Reach(L,2);Reach(L,3);}
    if(Lane==2){Reach(L,0);assert(L.Signal());}
    if(Lane==3){Reach(L,0);Reach(L,4);}
    assert(Flood(L.Flags,false).count({4200,0}));
    L.Step(.1,HallX+4200);
    if(Read)Reach(L,5);
    Reach(L,6);
    assert(!L.Step(1,0)&&L.Gate()==0&&L.Height()<0);
    assert(!L.Step(1,0)&&L.Gate()==0&&L.Height()==0);
    assert(!L.Step(1,0)&&L.Gate()>=350);
    assert(Flood(L.Flags,true).count({6300,800}));
    assert(L.Step(.1,100)&&!L.Step(.1,101));
    Run R;R.Arrive(L.Flags&Tideworks::Record);assert(R.Read==Read);
}
int main(){
    Geometry Body;Foundry::Suit(Body,Foundry::Petrol,false,true);
    for(int I=Foundry::BootL;I<Foundry::RegionCount;++I)assert(Body.Counts[I]>100);
    for(int Lane=0;Lane<4;++Lane)for(bool Log:{false,true})Route(Lane,Log);
    for(int Hz:{30,60,120}){
        for(bool Early:{false,true}){
            Run R;R.Caller=true;
            R.Signal();assert(!R.Recognised);
            R.Use(Station::Dispatch);
            auto Wait=[&](int N){for(int I=0;I<N*Hz;++I)R.Step(1./Hz);};
            Wait(5);
            if(Early){
                double Old=R.Cab;
                R.Signal();Wait(2);assert(R.Cab>Old);
                Wait(5);assert(R.Stage==Phase::Racing);
            }
            R.Use(Station::Return);Wait(5);R.Signal();
            if(Early){assert(R.Stage==Phase::Holding);R.Use(Station::Bell);}
            assert(R.Stage==Phase::Drawn);Wait(3);
            R.Use(Station::Dispatch);assert(R.Open());
        }
        for(double Speed:{0.,70.,155.,315.,535.}){
            Gait G;
            for(int I=0;I<Hz*5;I++){
                G.Advance(Speed/Hz,1./Hz);
                for(int Side:{-1,1}){
                    auto L=G.Sample(Side);
                    const double Boot=L.Shin-35*std::cos(L.ShinAngle*.01745329252);
                    assert(std::abs(Boot-L.Ankle)<.2 && L.Ankle>=-79);
                }
            }
            const auto FootX=[](const Leg& L){
                return L.Knee+35*std::sin(L.ShinAngle*.01745329252);
            };
            G.Cycle=.03;
            const double Start=FootX(G.Sample(-1));
            G.Advance(Speed/Hz,1./Hz);
            assert(std::abs(FootX(G.Sample(-1))-Start+Speed/Hz)<.02);
            for(int I=0;I<Hz;++I)G.Advance(0.,1./Hz);
            assert(G.Blend<.0001);
        }
    }
    puts("8 linked routes, moving regions, caller choices, stride and idle recovery passed");
}
