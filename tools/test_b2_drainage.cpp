#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGB2DrainageRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGInventoryRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCodecExpansion.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/B2DrainageArt.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <queue>
#include <vector>
using namespace B2Drain;

static void states(){
    for(unsigned f=0;f<32;++f)for(unsigned bits=0;bits<32;++bits){
        bool admitted=bits&1, court=bits&2, local=bits&4, up=bits&8, stopped=bits&16;
        unsigned s=Restore(f,admitted,court);
        assert(s==(admitted&&f<8?(court?f:f&3u):0));
        assert(Restore(s,admitted,court)==s);
        for(auto a:{Use::None,Use::Up,Use::Down,Use::Hold,Use::TakeCard,Use::Locked}){
            unsigned next=Next(a,f,admitted,local,up,stopped);
            bool allowed=admitted&&local&&f<8&&up==bool(f&4);
            unsigned expected=f;
            if(allowed){
                if(a==Use::Up&&!up)expected=f|4;
                if(a==Use::Down&&up)expected=f&~4u;
                if(a==Use::Hold&&!up&&stopped)expected=f|1;
                if(a==Use::TakeCard&&up)expected=f|2;
            }
            assert(next==expected);
        }
        CodecExpansion::Evidence e;
        e.atCourt=court;e.works=local;e.worksRoof=up;e.card5=Has(s,Card);e.hold=Has(s,Parked);
        using C=CodecExpansion::Context;
        auto c=CodecExpansion::Select(e);
        if(local&&court){
            assert(c==(up?(e.card5?C::Carry:C::Store):e.card5?C::Lobby:e.hold?C::Held:C::Works));
            const auto& r=CodecExpansion::Read(c);assert(*r.Id&&*r.Resistance&&*r.Command);
        }else assert(c<C::Works);
    }
    for(unsigned i=0;i<32;++i)
        assert(Reveal(i&1,i&2,i&4,i&8,i&16)==(i==28));
    for(unsigned start=0;start<8;++start)for(bool move:{true,false})for(bool save:{true,false}){
        unsigned live=start,disk=start;int undo=0,writes=0;
        bool moved=false;
        const bool ok=Travel(live,start^4u,[&]{moved=move;return move;},
            [&]{++writes;assert(moved&&live==(start^4u));if(save)disk=live;return save;},
            [&]{++undo;moved=false;});
        assert(ok==(move&&save)&&ok==moved&&writes==int(move)&&undo==int(move&&!save));
        assert(live==disk&&live==(ok?(start^4u):start));
    }
    for(bool parked:{true,false}){
        unsigned progress=parked?Parked|OnRoof:unsigned(OnRoof);
        bool owned=false;
        using R=InventoryRules::AwardResult;
        auto take=[&](bool saved){
            unsigned next=Next(Use::TakeCard,progress,true,true,true,false);
            return InventoryRules::DurableAward(owned,[&]{if(owned)return false;owned=true;return true;},
                [&]{return Keycards::Commit(progress,next,[&]{return saved;});});
        };
        assert(take(false)==R::SaveFailed&&!owned&&!Has(progress,Card));
        assert(take(true)==R::Committed&&owned&&Has(progress,Card));
        assert(take(true)==R::Rejected&&owned&&Has(progress,Card));
        assert(Has(progress,Parked)==parked&&Has(Restore(progress,true,false),Card));
    }
}
static void motion(){
    for(int hz:{30,60,120}){
        const double dt=1./hz;
        Cycle c;
        c.Step(dt,true,Start,0,38);assert(c.At==Phase::WarnWest);
        double t=0;
        while(!c.OnScale()&&t<12){
            const double prev=c.X;
            c.Step(dt,true,Desk.X,Desk.Y-120,38);t+=dt;
            assert(c.X<=prev&&prev-c.X<=Speed*dt+.001);
            if(t<Warning)assert(c.X==East);
        }
        assert(c.OnScale()&&std::abs(t-(Warning+(East-West)/Speed))<dt*2);
        const auto atScale=c;
        t=0;while(c.OnScale()&&t<4){c.Step(dt,true,Desk.X,500,38);t+=dt;}
        assert(c.At==Phase::WarnEast&&std::abs(t-Dwell)<dt);
        for(int i=0;i<9*hz&&c.At!=Phase::Rest;++i)c.Step(dt,true,Desk.X,500,38);
        assert(c.At==Phase::Rest&&c.X==East);
        c=atScale;c.Park();c.Step(dt,false,0,0,38);assert(c.X==West&&c.At==Phase::Held);
        c=Cycle{};
        for(int i=0;i<9*hz&&c.At!=Phase::WarnEast;++i)c.Step(dt,true,36000,0,38);
        assert(c.At==Phase::WarnEast&&c.X>36238&&c.X<36238+Speed*dt+.01);
        const auto stop=c.X;c.Step(dt,false,0,0,38);
        assert(c.At==Phase::Idle&&c.X==stop);
        c.Step(dt,true,0,0,38);assert(c.At==Phase::WarnEast&&c.X==stop);
        for(int i=0;i<8*hz&&c.At!=Phase::WarnWest;++i)c.Step(dt,true,36900,0,38);
        assert(c.At==Phase::WarnWest&&c.X<36900-238);
    }
    Cycle c;
    for(double dt:{-1.,0.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()})
        c.Step(dt,true,0,0,38);
    assert(c.At==Phase::Idle);
    c.Step(99,true,0,0,38);c.Step(99,true,0,0,38);assert(c.At==Phase::WarnWest&&c.X==East);
}

// 20 cm grid with conservative rectangular expansion for a 35 cm capsule.
// Filters isolate each branch, so a passing test cannot silently use the other path.
enum class Route { Direct, Drain, Any, NorthRoof, SouthRoof };
static bool path(Point from,Point to,Route route,bool card,int machine){
    const bool roof=route==Route::NorthRoof||route==Route::SouthRoof;
    auto floor=roof?RoofFloor:GroundFloor;
    auto valid=[&](Point p){
        if(std::abs(p.X-floor.X)>floor.W/2||std::abs(p.Y)>floor.D/2)return false;
        auto hit=[&](Rect r){return std::abs(p.X-r.X)<=r.W/2+35&&std::abs(p.Y-r.Y)<=r.D/2+35;};
        if(hit(Console(Departure(roof))))return false;
        if(roof){
            for(auto w:RoofWalls)if(hit(w))return false;
            if(hit(Console(Locker)))return false;
            if(p.X>=38960&&p.X<=40040&&(route==Route::NorthRoof?p.Y<0:p.Y>0))return false;
        }else{
            for(auto w:GroundWalls)if(hit(w))return false;
            if(hit(Console(Desk))||(!card&&hit(Shutter))||hit({machine,0,400,340}))return false;
            if(route==Route::Direct&&p.X<37500&&p.Y<-200)return false;
            if(route==Route::Drain&&p.X>34700&&p.X<37500&&p.Y>-260)return false;
        }
        return true;
    };
    std::vector<bool> seen(101*(floor.W/20+1));
    std::queue<Point> q;
    assert(valid(from)&&valid(to));q.push(from);
    while(!q.empty()){
        auto p=q.front();q.pop();
        if(!valid(p))continue;
        if(p.X==to.X&&p.Y==to.Y)return true;
        int i=((p.X-floor.X+floor.W/2)/20)*101+(p.Y+1000)/20;
        if(seen.at(i))continue;
        seen[i]=true;
        q.push({p.X+20,p.Y});q.push({p.X-20,p.Y});q.push({p.X,p.Y+20});q.push({p.X,p.Y-20});
    }
    return false;
}
static void layout(){
    constexpr Point MouthPoint{Start,0},Scale{West,540},Store{41100,380},Lobby{39000,0};
    constexpr Point UpPad{38200,400},DownPad{40320,-700};
    static_assert(Departure(true).Y<0&&Departure(false).Y>0);
    static_assert(Landing(true).Y>0&&Landing(false).Y<0);
    static_assert(Departure(true).X==DownPad.X&&DownPad.Y-Departure(true).Y==120);
    static_assert(Departure(false).X==UpPad.X&&Departure(false).Y-UpPad.Y==120);
    for(auto r:{Route::NorthRoof,Route::SouthRoof}){
        assert(path(Landing(true),Store,r,false,0)&&path(Store,DownPad,r,true,0));
        assert(path(Landing(true),DownPad,r,false,0)); // Leaving without Card 5 is legal.
    }
    for(int x=West;x<=East;x+=100){
        assert(path(MouthPoint,UpPad,Route::Drain,false,x));
        assert(path(Landing(false),MouthPoint,Route::Drain,false,x));
        assert(path(Landing(false),UpPad,Route::Any,false,x)); // Retry without a card.
    }
    for(int x:{West,36100,East}){
        assert(path(MouthPoint,Scale,Route::Direct,false,x));
        assert(path(Scale,UpPad,Route::Direct,false,x));
        assert(path(Landing(false),MouthPoint,Route::Direct,true,x));
        assert(!path(Landing(false),Lobby,Route::Any,false,x));
        assert(path(Landing(false),Lobby,Route::Any,true,x)&&path(Lobby,UpPad,Route::Any,true,x));
    }
    assert(!path(MouthPoint,UpPad,Route::Direct,false,35700));
    static_assert(Ground(38200,200,-11)&&!Upstairs(38200,200,-11));
    static_assert(Upstairs(38200,200,589)&&!Ground(38200,200,589));
    static_assert(!District(38200,200,280)&&!District(41100,500,-11));
    int parts=0;
    auto draw=[&](Foundry::Finish f,double,double,double,double w,double d,double h,double=0,double=0){
        assert(f<Foundry::Count&&w>0&&d>0&&h>0);++parts;
    };
    B2WorksArt::Machine(draw);B2WorksArt::Blade(draw);
    B2WorksArt::Deck(draw,false);B2WorksArt::Deck(draw,true);
    assert(parts>300);
}
int main(){
    states();motion();layout();
    std::puts("B2 drainage: checkpoint, lift, card, sightline, motion, art and branch clearance checks passed.");
}
