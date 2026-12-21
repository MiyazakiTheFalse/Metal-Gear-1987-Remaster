#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/FreightChannel.h"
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
// 40 cm player envelope. Keep the yard entry jambs in the model.
static bool Blocked(double X,double Y,bool Rail,bool Issue){
    if(X< -3320||X>200||Y< -1860||Y>1040||(X>=-60&&std::abs(Y)>120))return true;
    if(Y< -1040 && (X< -2400 || X> -300))return true;
    auto Hits=[&](Tideworks::Rect B){
        return 2*std::abs(X-B.X)<B.W+80 && 2*std::abs(Y-B.Y)<B.D+80;
    };
    if(!Rail && Hits(Sorting::Gate))return true;
    if(!Issue)for(auto B:Sorting::Grilles)if(Hits(B))return true;
    for(auto B:Sorting::Walls)if(Hits(B))return true;
    for(auto B:Sorting::Posts)if(Hits(B))return true;
    return false;
}
static std::set<Cell> WalkSort(int Lane,bool Rail,bool Issue){
    std::queue<Cell> Q;
    std::set<Cell> Seen;
    Q.emplace(-3100,0);
    while(!Q.empty()){
        auto [X,Y]=Q.front();Q.pop();
        if(Lane*Y<0 || (!Lane && Y!=0))continue;
        if(Blocked(X,Y,Rail,Issue)||!Seen.emplace(X,Y).second)continue;
        Q.emplace(X+20,Y);Q.emplace(X-20,Y);Q.emplace(X,Y+20);Q.emplace(X,Y-20);
    }
    return Seen;
}
// Sample the engine's eye-to-torso trace against the solid boxes, with the
// sightline to the two posts evaluated at actual standoff on their fronts.
static bool Sight(const Watchman& G,double X,double Y,bool Rail,bool Low=false,bool Issue=false){
    if(std::hypot(G.X-X,G.Y-Y)>850.)return false;
    auto Crosses=[&](Tideworks::Rect B){
        double Near=0.,Far=1.;
        auto Slab=[&](double A,double D,double Centre,double Half){
            double Lo=Centre-Half-A,Hi=Centre+Half-A;
            if(std::abs(D)<.0001)return Lo<=0 && Hi>=0;
            if(D<0)std::swap(Lo,Hi);
            Near=std::max(Near,Lo/D);Far=std::min(Far,Hi/D);
            return Near<=Far;
        };
        return Slab(G.X,X-G.X,B.X,B.W*.5)&&Slab(G.Y,Y-G.Y,B.Y,B.D*.5)&&Slab(146,Low?-54:-4,B.H*.5,B.H*.5);
    };
    if(!Rail && Crosses(Sorting::Gate))return false;
    if(!Issue)for(auto B:Sorting::Grilles)if(Crosses(B))return false;
    for(auto B:Sorting::Walls)if(Crosses(B))return false;
    for(auto B:Sorting::Posts)if(Crosses(B))return false;
    return true;
}
static bool Notice(Watchman G,double X,double Y,bool Open){
    G.Step(1./60,X,Y,0,Sight(G,X,Y,Open));
    return G.State==Mood::Checking;
}
static void InspectionTest(int Hz){
    const double Dt=1./Hz;
    Sorting::Passage P;
    auto& G=P.Inspector;
    Run R;
    int Phone=0,Rail=0,Safe=0,Best=0,Passes=0;
    for(int I=0;I<Hz*120;++I){
        if(Blocked(G.X,G.Y,false,false))std::fprintf(stderr,"blocked %.1f %.1f\n",G.X,G.Y);
        assert(!Blocked(G.X,G.Y,false,false));
        assert(!Sight(G,-3100,0,true));
        assert(!Sight(G,-2260,-860,true));
        assert(!Sight(G,-1900,-1680,true,false,true));
        if(Notice(G,-1460,860,false)){++Phone;Safe=0;}else Best=std::max(Best,++Safe);
        if(Notice(G,-1640,0,true))++Rail;
        int Start=G.From;
        P.Observe(R,Dt,-3100,0,0,false);
        if(G.From!=Start&&G.From==1)++Passes;
    }
    assert(Passes>=3 && Phone>Hz*10 && Phone<Hz*60 && Rail<Phone && Best>=Hz*6);
    std::printf("%d Hz, rounds %d, phone visible %.1f%%, longest break %.1fs, rail visible %.1f%%\n",
        Hz,Passes,Phone*100./(Hz*120),Best*Dt,Rail*100./(Hz*120));
}
// Test the actual patrol with a walking and running arrival. Use the west side
// of the striped partition to approach the phone, leaving the rail alone.
struct Walkthrough{
    Sorting::Passage P;
    Run R;
    int Hz;
    double X=-3100,Y=0,Clock=0,First=-1;
    bool Question=false,Challenge=false;
    explicit Walkthrough(int Rate):Hz(Rate){}
    void Sample(double Speed){
        const auto& G=P.Inspector;
        double Dt=1./Hz;
        Clock+=Dt;
        P.Step(Dt,R.Caller);
        if(Blocked(X,Y,P.Rise>=180,P.IssueRise>=180))
            std::fprintf(stderr,"blocked path x=%.1f y=%.1f\n",X,Y);
        assert(!Blocked(X,Y,P.Rise>=180,P.IssueRise>=180));
        P.Observe(R,Dt,X,Y,Speed,Sight(G,X,Y,P.Rise>=146,Speed==112,P.IssueRise>=146));
        assert(!Blocked(G.X,G.Y,false,false));
        if(G.State==Mood::Checking&&!Question){Question=true;First=Clock;}
        if(G.State==Mood::Challenge)Challenge=true;
    }
    void Wait(int Seconds){for(int F=0;F<Hz*Seconds;++F)Sample(0);}
    void Go(double A,double B,double Speed){
        const double SX=X,SY=Y;
        const int N=std::ceil(std::hypot(A-X,B-Y)*Hz/Speed);
        for(int J=1;J<=N;++J){
            X=SX+(A-SX)*J/N;Y=SY+(B-SY)*J/N;Sample(Speed);
        }
    }
    void Print(){
        Go(-2260,-860,315);
        assert(P.Use(Sorting::Scales,R));
    }
    void South(double Speed){
        Go(-2060,380,Speed);Go(-1920,840,Speed);Go(-1460,860,Speed);
        assert(P.Use(Sorting::Phone,R));
        Wait(3);
    }
};
static void Scenarios(int Hz){
    for(double Speed:{315.,535.}){
        Walkthrough Fast(Hz);Fast.R.Caller=true;
        Fast.Go(160,0,Speed);
        assert(!Fast.R.Reports);
        Walkthrough Early(Hz);
        Early.South(Speed);
        // An observant player can also follow the departing watch without
        // printing or wearing anything. Ten seconds samples one such phase.
        Walkthrough Patient(Hz);
        Patient.Wait(10);
        Patient.South(Speed);
        assert(!Patient.Question);
        Walkthrough Diversion(Hz);
        Diversion.Go(-2260,-860,315);
        Walkthrough Control=Diversion;
        assert(Diversion.P.Use(Sorting::Scales,Diversion.R));
        // Counterfactual: open the same grilles at the same instant, but
        // preserve the original round. Isolate the effect of answering.
        Control.P.Weighed=true;
        Control.South(Speed);
        Diversion.South(Speed);
        assert(Early.Challenge && Control.Challenge && !Diversion.Question);
        std::printf("%d Hz %.0f cm/s   direct phone noticed at %.1fs, same detour without bell %.1fs, with bell clear\n",
            Hz,Speed,Early.First,Control.First);
    }
    Walkthrough D(Hz);
    D.Print();D.Go(-1960,-860,315);D.Go(-1960,-1680,315);
    assert(D.P.Use(Sorting::Peg,D.R));
    D.Go(-1960,-1230,315);D.Go(-480,-1230,315);
    D.Go(-480,-360,315);D.Go(-1580,-220,315);
    D.Go(-1580,855,315);D.Go(-1460,860,315);
    assert(D.P.Use(Sorting::Phone,D.R));
    D.Wait(2);
    D.Go(-1580,760,315);D.Go(-1580,0,315);D.Go(160,0,315);
    assert(!D.Question && D.R.CanRelieve());
}
static void WatchResponse(int Hz){
    using namespace Sorting;
    const double Dt=1./Hz;
    Run R;
    Passage Source;
    // Request the bell every half second of the round in independent runs.
    // This includes pauses, both directions on the rail and the phone turn.
    for(int Sample=0;Sample<80;++Sample){
        auto P=Source;
        Run Copy;
        assert(P.Use(Scales,Copy) && P.Answering);
        int Visits=0;
        for(int I=0;I<30*Hz;++I){
            auto& G=P.Inspector;
            int Before=G.From;
            P.Observe(Copy,Dt,-2260,-860,0,false);
            P.Step(Dt,false);
            if(G.From==0 && Before!=0)++Visits;
            assert(!Blocked(G.X,G.Y,false,false));
            assert(G.LastX==0 && G.LastY==0);
        }
        assert(!P.Answering && Visits==1 && !P.Use(Scales,Copy));
        assert(!P.BellTime);
        for(int I=0;I<Hz/2;++I)Source.Observe(R,Dt,-3100,0,0,false);
    }
    Passage Early;
    assert(Early.Use(Scales,R) && Early.Answering);
    Early.Observe(R,Dt,-950,-100,315,true);
    assert(Early.Inspector.State==Mood::Checking && !Early.Answering);
    // A live challenge takes priority even if the bell and contact coincide.
    Passage Active;
    for(int I=0;I<Hz;++I)Active.Observe(R,Dt,-950,-100,535,true);
    assert(Active.Inspector.State==Mood::Challenge);
    assert(Active.Use(Scales,R)&&!Active.Answering);
    assert(!Active.Present(R));
    auto Lost=Active;
    Lost.Observe(R,Dt,-2000,0,0,false);
    assert(Lost.Inspector.State==Mood::Search && Lost.Inspector.LastX==-950);
    for(int I=0;I<Hz*13;++I)Lost.Observe(R,Dt,-3050,0,0,false);
    assert(Lost.Inspector.State==Mood::Round && !R.Reports);
    auto Report=Active;
    for(int I=0;I<Hz*4;++I)Report.Observe(R,Dt,-950,-100,315,true);
    assert(R.Reports==1 && Report.Inspector.State==Mood::Clearing);
    Run Tag;Tag.Caller=true;
    assert(Active.Present(Tag)&&!Tag.Recognised);
    for(int I=0;I<Hz*16;++I)
        Active.Observe(Tag,Dt,Active.Inspector.X+50,Active.Inspector.Y,535,true);
    assert(Active.Inspector.State==Mood::Challenge&&!Active.Present(Tag));
    auto InVest=Passage{};
    Run Worker;
    assert(!InVest.Use(Peg,Worker) && InVest.Use(Scales,Worker));
    for(int I=0;I<2*Hz;++I)InVest.Step(Dt,false);
    assert(InVest.Use(Peg,Worker) && !InVest.Use(Peg,Worker));
    for(int I=0;I<3*Hz;++I)
        InVest.Observe(Worker,Dt,InVest.Inspector.X+50,InVest.Inspector.Y,315,true);
    assert(InVest.Inspector.State==Mood::Round);
    for(int I=0;I<Hz;++I)
        InVest.Observe(Worker,Dt,InVest.Inspector.X+50,InVest.Inspector.Y,535,true);
    assert(InVest.Inspector.State==Mood::Challenge);
    InVest.Observe(Worker,Dt,InVest.Inspector.X+50,InVest.Inspector.Y,0,true);
    assert(InVest.Inspector.State==Mood::Challenge);
    // Same sightline past the low south parcel, measured at both eye heights.
    Watchman Look;
    Look.X=-959;Look.Y=420;
    assert(Sight(Look,-1520,420,false)&&!Sight(Look,-1520,420,false,true));
}
static void Handover(int Hz){
    using namespace Sorting;
    // Both clue orders, existing seals, failed bluff and watch report.
    for(int Mask=0;Mask<64;++Mask){
        Run R;
        Passage P;
        R.Arrive(Mask&1,Mask&2);
        R.Reports=(Mask&4)?1:0;
        const bool PhoneFirst=Mask&8;
        if(PhoneFirst)assert(P.Use(Phone,R));
        assert(!R.OfferRelief());
        assert(P.Use(Scales,R) && R.DeskCopy);
        assert(R.Proof()==bool(Mask&1)); // never count the same seal twice
        for(int I=0;I<Hz*2;++I)P.Step(1./Hz,false);
        assert(P.IssueRise==320 && P.Use(Peg,R));
        if(!PhoneFirst){
            assert(!R.OfferRelief());
            assert(P.Use(Phone,R));
        }
        assert(!P.Use(Phone,R));
        assert(R.CanBluff());
        if(Mask&16){
            R.Bluff();
            assert(!R.OfferRelief());
            for(int I=0;I<11*Hz;++I)R.Step(1./Hz);
            assert(R.Stage==Phase::Waiting && !R.CanBluff());
        }
        if(Mask&20){
            assert(R.NeedsNumber() && !R.OfferRelief());
            R.Use(Station::Register);
            assert(R.Proof());
            Run Evidence=R;
            Evidence.Use(Station::Intercom);
            assert(Evidence.Challenged && !Evidence.Relieved);
        }
        Run Race=R;
        Race.Step(6);Race.Use(Station::Dispatch);
        assert(Race.Stage==Phase::Racing && !Race.OfferRelief());
        assert(R.OfferRelief()&&!R.OfferRelief());
        assert(R.Relieved && R.Witness && !R.Challenged && !R.CanBluff());
        R.Step(30);
        bool Take=Mask&32;
        R.Use(Take?Station::Return:Station::Dispatch);
        assert(R.Open() && R.Amnesty==Take);
        R.Use(Station::Exit);assert(!R.Outcome());
        R.Use(Station::Receipt);R.Use(Station::Exit);
        assert(R.Outcome()==(Take?2u:1u) && !R.OfferRelief());
    }
}
static void ChannelTest(int Hz){
    using namespace Sorting;
    Passage P;
    Run R;
    Channel C;
    const double Dt=1./Hz;
    auto Request=[&](bool Inside=false){
        assert(Channel::Available(R,P,true));
        C.Ask(Advice(R,P,true,Inside));
        assert(C.Active()&&C.Call.Question&&C.Call.Answer&&C.Call.Detail);
    };
    Request();
    assert(!C.Direct && std::strstr(C.Call.Answer,"Control"));
    Request();assert(C.Direct && std::strstr(C.Call.Detail,"scales"));
    for(int I=0;I<8*Hz;++I)C.Tick(Dt,true);
    assert(!C.Active() && !C.Direct && !P.Weighed && !R.CanBluff());
    P.Focus=Scales;
    Request();
    assert(!C.Direct && std::strstr(C.Call.Answer,"East"));
    assert(P.Use(Scales,R));
    P.Focus=Peg;
    Request(true);
    assert(!C.Direct && std::strstr(C.Call.Answer,"weren't assigned"));
    C.Close();
    R.Crew=true;
    Request(true);assert(std::strstr(C.Call.Answer,"yesterday"));
    assert(P.Use(Peg,R));
    P.Focus=-1;
    Request();
    assert(!C.Direct && !R.CanRelieve() && std::strstr(C.Call.Detail,"phone"));
    assert(P.Use(Phone,R));
    Request();assert(!C.Direct && R.CanRelieve());
    C.Tick(Dt,false);assert(!C.Active());
    R.Reports=1;
    Request();assert(!R.CanRelieve() && std::strstr(C.Call.Detail,"register"));
    R.Use(Station::Register);
    Request();assert(R.CanRelieve() && std::strstr(C.Call.Detail,"Intercom"));
    assert(R.OfferRelief() && !Channel::Available(R,P,false));

    Run Disguised;Disguised.Vest=true;
    Passage Stationary;
    auto& G=Stationary.Inspector;
    // Face the inspector from the receiving end of the inspection lane.
    G.Start(Inspection,false,1);
    const double X=G.X,Y=G.Y+148;
    for(int I=0;I<Hz;++I)Stationary.Observe(Disguised,Dt,X,Y,0,true);
    assert(Stationary.BadgeWarning() && G.State==Mood::Round);
    assert(!Channel::Available(Disguised,Stationary,true));
    auto Pass=Stationary;
    Pass.Observe(Disguised,Dt,X,Y,315,true);
    assert(!Pass.BadgeWarning() && Pass.Inspector.State==Mood::Round);
    auto Hidden=Stationary;
    for(int I=0;I<Hz*6;++I)Hidden.Observe(Disguised,Dt,X,Y,0,false);
    assert(!Hidden.BadgeWarning() && Hidden.Inspector.State==Mood::Round);
    for(int I=0;I<Hz*4;++I)Stationary.Observe(Disguised,Dt,X,Y,0,true);
    assert(G.State==Mood::Challenge && !Disguised.Reports);
    assert(!Channel::Available(Disguised,Stationary,true));
    Stationary.Observe(Disguised,Dt,X,Y,0,false);
    assert(G.State==Mood::Search && !Channel::Available(Disguised,Stationary,true));
}
static void SortingRoutes(){
    assert(WalkSort(0,false,false).count({160,0})==0);
    assert(WalkSort(0,true,false).count({160,0}));
    auto North=WalkSort(-1,false,false);
    assert(North.count({160,0})&&North.count({-2260,-860}));
    assert(!North.count({-1900,-1680})&&!WalkSort(-1,true,false).count({-1900,-1680}));
    auto Issue=WalkSort(-1,true,true);
    for(Cell C:{Cell{-1960,-1100},{-1900,-1680},{-480,-1100},{160,0}})assert(Issue.count(C));
    auto South=WalkSort(1,false,false);
    assert(South.count({160,0})&&South.count({-1460,860}));
    for(int Hz:{30,60,120}){InspectionTest(Hz);Scenarios(Hz);WatchResponse(Hz);Handover(Hz);ChannelTest(Hz);}
    for(int Hz:{30,60,120})for(bool Tag:{false,true}){
        Sorting::Passage P;
        Run R;R.Caller=Tag;
        for(int I=0;I<2*Hz;++I)P.Step(1./Hz,Tag);
        assert(P.Rise==(Tag?360:0));
        assert(!P.Use(-1,R)&&P.Use(1,R)&&!P.Use(1,R));
        assert(P.Used(Sorting::Phone,R)&&R.HeardDispatch);
        assert(R.CanBluff()&&!R.Register);
        R.Bluff();R.Step(11);
        assert(!R.CanBluff() && R.Stage==Phase::Waiting);
        assert(P.Use(0,R)&&!P.Use(0,R));
        for(int I=0;I<2*Hz;++I)P.Step(1./Hz,Tag);
        assert(P.Rise==360&&!R.Recognised);
        R.Arrive(true);R.Arrive(false,true);
        assert(R.CanChallenge());
    }
    puts("Sorting floor: both aisles, centre rail, 240 bell phases and 192 handovers passed");
}
int main(){
    SortingRoutes();
    BreakRoom();
    for(int Hz:{30,60,120})StaffTest(Hz);
    Geometry Hanging,Worn;
    Foundry::Suit(Hanging,Foundry::Petrol,false,false,Foundry::Workwear::Hanger);
    Foundry::Suit(Worn,Foundry::Petrol,false,true,Foundry::Workwear::Relief);
    assert(Hanging.Counts[Foundry::Torso]>100 && Worn.Counts[Foundry::Torso]>Hanging.Counts[Foundry::Torso]);
    for(int I=Foundry::BootL;I<Foundry::ForearmL;++I)assert(!Hanging.Counts[I] && Worn.Counts[I]>100);
    assert(!Worn.Counts[Foundry::ForearmL] && !Worn.Counts[Foundry::ForearmR]);
    Geometry Body;Foundry::Suit(Body,Foundry::Petrol,false,true);
    for(int I=Foundry::BootL;I<Foundry::ForearmL;++I)assert(Body.Counts[I]>100);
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
