#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/SortingFloor.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightGait.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightLink.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FoundrySuit.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightWatch.h"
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
    if(X<1460||Y< -1140||Y>1790||(Y>1200&&(X<2180||X>3650))||X>6300)return true;
    if(X>=5540 && (!Up||std::abs(Y-800)>Width/2-40))return true;
    for(auto B:Addition)
        if(2*std::abs(X-B.X)<B.W+80&&2*std::abs(Y-B.Y)<B.D+80)return true;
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
void StaffTest(int Hz){
    Watch W;
    const double Dt=1./Hz;
    for(auto& G:W.Guards){
        std::set<int> Visited;
        for(int F=0;F<Hz*120;F++){
            G.Step(Dt,0,0,0,false);
            assert(!Solid(std::lround(G.X),std::lround(G.Y),0,false));
            Visited.insert(G.From);
        }
        assert(int(Visited.size())==Beats[G.Route].Count);
    }
    W=Watch{};
    auto& G=W.Guards[0];
    for(int I=0;I<Hz;++I)G.Step(Dt,2320,-850,420,true);
    assert(G.State==Mood::Challenge);
    G.Step(Dt,1610,0,0,false);
    assert(G.State==Mood::Search && G.LastX==2320 && G.LastY==-850);
    for(int I=0;I<7*Hz;++I)G.Step(Dt,0,0,0,false);
    assert(G.State==Mood::Caution);
    for(int I=0;I<5*Hz;++I)G.Step(Dt,0,0,0,false);
    assert(G.State==Mood::Round);
    G.Start(0);
    for(int I=0;I<Hz;++I)G.Step(Dt,2320,-850,125,true);
    assert(G.State==Mood::Checking && !W.Present(true));
    for(int I=0;I<2*Hz;++I)G.Step(Dt,2320,-850,125,true);
    assert(!W.Present(false) && W.Present(true) && W.Checks==1);
    for(int I=0;I<16*Hz;++I)G.Step(Dt,G.X+40,G.Y,450,true);
    assert(W.Challenged() && !W.Present(true));
    W=Watch{};
    for(int I=0;I<5*Hz;++I)if(G.Step(Dt,2320,-850,420,true))W.Report(0);
    assert(W.Reports==1 && W.Guards[1].State==Mood::Search && W.Guards[2].State==Mood::Round);
    W=Watch{};W.LastPanel=1;
    assert(W.Ring() && G.State==Mood::Search && !W.Ring());
    for(int I=0;I<Hz*30;++I){
        G.Step(Dt,0,0,0,false);
        assert(!Solid(std::lround(G.X),std::lround(G.Y),0,false));
    }
    assert(G.State==Mood::Round);
}
void BreakRoom(){
    Link L;
    assert(!L.Use(ClockIndex));
    Reach(L,2);Reach(L,ClockIndex);
    assert(!L.Called && L.Crew && !L.Use(ClockIndex));
    const auto Cells=Flood(L.Flags,false);
    for(auto C:{Cell{2380,1200},Cell{3460,1200},Cell{2940,1620}})assert(Cells.count(C));
    assert(!Cells.count({4200,800}));
    Reach(L,3); L.Step(.1,HallX+4200);Reach(L,6);
    Run Help,Reported,Normal;
    Help.Crew=true;Reported.Reports=1;
    for(auto* R:{&Help,&Reported,&Normal}){
        R->Use(Station::Dispatch);R->Step(7);
    }
    assert(Reported.Resets==1&&Normal.Resets==0);
    Normal.Step(2);Help.Step(2);
    assert(Normal.Resets==1&&Help.Resets==0);
}
// Constrain the flood to each individual aisle so one working bypass
// cannot mask a blocked neighbour. Include the yard jambs at the seam.
void SortingRoutes(){
    for(int Lane:{-1,0,1}){
        std::queue<Cell> Q;
        std::set<Cell> Seen;
        Q.emplace(-3100,0);
        while(!Q.empty()){
            auto [X,Y]=Q.front();Q.pop();
            if(X< -3320||X>200||std::abs(Y)>1040||(X>=-60&&std::abs(Y)>120))continue;
            if(Lane*Y<0 || (!Lane && Y!=0))continue;
            auto Hits=[&](Tideworks::Rect B){
                return 2*std::abs(X-B.X)<B.W+80 && 2*std::abs(Y-B.Y)<B.D+80;
            };
            bool Blocked=Lane!=0 && Hits(Sorting::Gate);
            for(auto B:Sorting::Walls)Blocked|=Hits(B);
            for(auto B:Sorting::Posts)Blocked|=Hits(B);
            if(Blocked||!Seen.emplace(X,Y).second)continue;
            Q.emplace(X+20,Y);Q.emplace(X-20,Y);Q.emplace(X,Y+20);Q.emplace(X,Y-20);
        }
        assert(Seen.count({160,0}));
        if(Lane<0)assert(Seen.count({-2000,-860}));
        if(Lane>0)assert(Seen.count({-1460,860}));
    }
    for(int Hz:{30,60,120})for(bool Tag:{false,true}){
        Sorting::Passage P;
        Run R;R.Caller=Tag;
        for(int I=0;I<2*Hz;++I)P.Step(1./Hz,Tag);
        assert(P.Rise==(Tag?360:0));
        assert(!P.Use(-1)&&P.Use(1)&&!P.Use(1));
        R.HeardDispatch=P.Heard;
        assert(R.CanBluff()&&!R.Register);
        R.Bluff();R.Step(11);
        assert(!R.CanBluff() && R.Stage==Phase::Waiting);
        assert(P.Use(0)&&!P.Use(0));
        for(int I=0;I<2*Hz;++I)P.Step(1./Hz,Tag);
        assert(P.Rise==360&&!R.Recognised);
        R.Arrive(true);R.Arrive(false,true);
        assert(R.CanChallenge());
    }
    puts("Sorting floor: both aisles, centre rail, stations and recovery passed");
}
int main(){
    SortingRoutes();
    BreakRoom();
    for(int Hz:{30,60,120})StaffTest(Hz);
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
            if(Early){assert(R.Stage==Phase::Holding);R.Use(Station::Intercom);}
            assert(R.Stage==Phase::Drawn);Wait(3);
            R.Use(Station::Dispatch);assert(R.Open());
        }
        Gait Low;
        for(int F=0;F<Hz*4;++F){
            Low.Advance(112./Hz,1./Hz,true);
            for(int S:{-1,1}){
                auto L=Low.Sample(S);
                assert(L.Ankle>=-79 && std::abs(L.Shin-35*std::cos(L.ShinAngle*.01745329252)-L.Ankle)<.2);
            }
        }
        assert(Low.Dip()>32);
        for(int F=0;F<Hz;++F)Low.Advance(0,1./Hz);
        assert(Low.Dip()<.001);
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
