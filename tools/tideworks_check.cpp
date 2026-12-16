// Standalone validation of the exact tables consumed by the runtime.
#include "../unreal/MGRemaster/Source/MGRemaster/Private/TideworksArt.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/RescueRounds.h"
#include <algorithm>
#include <functional>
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
bool Solid(int X,int Y,unsigned State,unsigned M=31,bool Crew=false)
{
    if (X<-1190 || X>5540 || (Y>1140||Y< -1840) || (X<1400 && std::abs(Y)>440)) return true;
    for(int x : {-300,470,1400})
        if (std::abs(X-x)<60 && (std::abs(Y)>105 || (x==-300 && !(M&4)) || (x==470 && !(M&16)))) return true;
    for(int x : {-900,110}) if(Inside(X,Y,x,240,180,90)) return true;
    if(Y< -1140 && (X<2460||X>5300))return true;
    auto Hit=[&](Rect R){return Inside(X,Y,R.X,R.Y,R.W,R.D);};
    if(!Gallery::West(State)&&Hit(Gallery::Doors[0]))return true;
    if(!Gallery::East(State,Crew)&&Hit(Gallery::Doors[1]))return true;
    for(auto R:Gallery::Walls)if(Hit(R))return true;
    for(auto r:Blocks) if(!Gallery::Replaced(r)&&!(State&r.Gate)&&Inside(X,Y,r.X,r.Y,r.W,r.D)) return true;
    for(auto c:Controls) if(Inside(X,Y,c.X,c.Y,50,50)) return true;
    return false;
}
constexpr int W=341,H=153;
int Index(int x,int y){return (x+1200)/20+W*((y+1880)/20);}
auto Flood(unsigned R,unsigned M,bool Crew=false)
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
            if(Solid(x,y,R,M,Crew)) continue;
            int& cell=d[Index(x,y)];
            if(cell>=0) continue;
            cell=d[Index(p.X,p.Y)]+20;
            q.push({x,y});
        }
    }
    return d;
}

// Shortest walks on an eight-way grid. Keep the actual approach costs
// between interactions. No diagonal cuts across a solid cell.
using Costs=std::vector<double>;
constexpr double Unreachable=1.e9;
Costs Start(int X,int Y){
    Costs D(W*H,Unreachable);
    D[Index(X,Y)]=0;
    return D;
}
Costs Walk(Costs D,unsigned Flags,unsigned Mission=31,bool Crew=false){
    using Node=std::pair<double,int>;
    std::priority_queue<Node,std::vector<Node>,std::greater<Node>> Q;
    std::vector<bool> Free(W*H);
    for(int I=0;I<W*H;++I){
        Free[I]=!Solid(I%W*20-1200,I/W*20-1880,Flags,Mission,Crew);
        if(D[I]<Unreachable){assert(Free[I]);Q.emplace(D[I],I);}
    }
    while(!Q.empty()){
        auto [Cost,I]=Q.top();Q.pop();
        if(Cost>D[I])continue;
        for(int DX:{-1,0,1})for(int DY:{-1,0,1}){
            int J=I+DX+W*DY;
            if(!Free[J]||!Free[I+DX]||!Free[I+DY*W])continue;
            double Next=Cost+(DX&&DY?std::sqrt(800.):20.);
            if(Next<D[J]){D[J]=Next;Q.emplace(Next,J);}
        }
    }
    return D;
}
Costs Approach(Costs D,int X,int Y,unsigned Flags,int Range=150){
    for(int I=0;I<W*H;++I){
        if(D[I]>=Unreachable)continue;
        const int A=I%W*20-1200,B=I/W*20-1880;
        if(std::hypot(X-A,Y-B)>Range){D[I]=Unreachable;continue;}
        auto Trace=[&](Rect R){
            if((R.Gate&Flags)||(X==R.X&&Y==R.Y))return;
            for(int K=1;K<=30;++K){
                if(Inside(A+(X-A)*K/30,B+(Y-B)*K/30,R.X,R.Y,R.W-78,R.D-78))D[I]=Unreachable;
            }
        };
        for(auto R:Blocks)if(!Gallery::Replaced(R))Trace(R);
        for(auto R:Gallery::Walls)Trace(R);
    }
    return D;
}
double Best(const Costs& D){
    const double Value=*std::min_element(D.begin(),D.end());assert(Value<Unreachable);return Value/100.;
}
double Journey(unsigned Flags,std::initializer_list<int> Posts){
    auto D=Start(1620,0);
    for(int I:Posts){
        const auto& C=Controls[I];
        if(Flags&Open)Flags|=Quay;
        assert(CanUse(Flags,C));
        D=Approach(Walk(D,Flags),C.X,C.Y,Flags);
        if(I==5||I==6)for(int J=0;J<W*H;++J)if(J%W*20-1200<4060)D[J]=Unreachable;
        Flags|=C.Bit;
    }
    return Best(D);
}
void Compare(){
    const auto Entry=Walk(Start(-960,0),0,3);
    const auto TagPost=Controls[0];
    const auto TagVisit=Approach(Entry,TagPost.X,TagPost.Y,0);
    const double Direct=Entry[Index(-400,0)]/100.;
    const double Pickup=Walk(TagVisit,Tag,3)[Index(-400,0)]/100.;
    assert(Pickup>=Direct && Pickup<Direct+1.);
    std::printf("Cell approach %.2fm, including service tag %.2fm\n",Direct,Pickup);
    for(bool Archive:{false,true}){
        const double North=Archive?Journey(Intake,{1,5,6}):Journey(Intake,{1,6});
        const double South=Archive?Journey(Intake,{2,3,5,6}):Journey(Intake,{2,3,6});
        const double Centre=Archive?Journey(Intake|Tag,{4,5,6}):Journey(Intake|Tag,{4,6});
        if(Archive)assert(North<Centre&&Centre<South);
        else assert(Centre<South&&South<North);
        std::printf("%s   I %.2fm   II %.2fm   III %.2fm\n",Archive?"Archive":"Direct",North,South,Centre);
    }
}

int main(int argc,char**)
{
    if(argc>1)
    {
        for(auto r:Blocks) std::printf("B %d %d %d %d %d %u\n",r.X,r.Y,r.W,r.D,r.H,r.Gate);
        for(auto c:Controls) std::printf("C %d %d %d %u %u|%s|%s|%s\n",c.X,c.Y,c.Marks,c.Bit,c.Needs,c.Label,c.Result,c.Denied);
        return 0;
    }
    Compare();
    constexpr unsigned Key=Tag|Intake, Linked=Gallery::Connect(Key);
    static_assert(Linked==(Key|Override));
    static_assert(Gallery::Enter(Linked,4180,-1440)==Linked);
    static_assert(Gallery::Enter(Linked,4180,-1100)==(Linked|Quay));
    static_assert(!Gallery::ValidLine(Key)&&Gallery::ValidLine(Linked));
    static_assert(Gallery::Resume(Linked,31,true).Y== -1570);
    static_assert(Gallery::Resume(Linked|Quay,63,true).X==5180);
    auto AtDesk=Approach(Walk(Start(1620,0),Key),3800,-1760,Key);
    const auto FromDesk=Walk(AtDesk,Linked,31,true);
    const auto ArchiveVisit=Approach(FromDesk,4780,-1080,Linked|Quay);
    const double GalleryTrip=Best(Approach(Walk(ArchiveVisit,Linked|Quay|Record,31,true),5360,800,Linked|Quay|Record));
    std::printf("Gallery via desk and archive %.2fm\n",GalleryTrip);
    assert(GalleryTrip<Journey(Intake,{2,3,5,6}));
    for(unsigned S=0;S<256;++S){
        if(!Valid(S))continue;
        for(bool Crew:{false,true}){
            if(Crew&&!Gallery::ValidLine(S))continue;
            auto F=Flood(S,31,Crew);
            assert((F[Index(3800,-1620)]>=0)==Gallery::West(S));
            assert((F[Index(2680,-1200)]>=0)==Gallery::West(S));
            assert((F[Index(4180,-1200)]>=0)==Gallery::East(S,Crew));
            assert((F[Index(4200,0)]>=0)==bool(S&Open));
            const auto Spawn=Gallery::Resume(S,31,Crew);
            assert(!Solid(Spawn.X,Spawn.Y,S,31,Crew));
        }
    }
    for(unsigned Side:{unsigned(Relay),unsigned(Vent|Wheel)}){
        const unsigned Reverse=Intake|Side|Quay|Record;
        assert(!Gallery::West(Reverse^Record));
        assert(Gallery::Connect(Reverse)==Reverse);
        assert(Gallery::ValidLine(Reverse)&&Gallery::East(Reverse,false));
        assert(Walk(Start(4840,-940),Reverse)[Index(2680,-1040)]<Unreachable);
    }
    int boxes=0,lights=0;
    auto checkBox=[&](Foundry::Finish,double,double,double,double w,double d,double h,auto...){
        assert(w>0&&d>0&&h>0);
        ++boxes;
    };
    Foundry::Annex(checkBox,[&](auto...){++lights;});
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
