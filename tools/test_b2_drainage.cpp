#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGB2DrainageRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFireSectorRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFireTrooperRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGLateContactRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBloodyBradRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGDesertTwoRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFloodedRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGCowardDuckRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGTX55SurveyRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGEscapeRehearsalRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGLateCampaignIntegration.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRescueRankRules.h"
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
    // Independent expected matrix. Include corrupted flags, absent admission,
    // each actual floor, both lift directions and all optional branches.
    for(unsigned f=0;f<64;++f)for(unsigned bits=0;bits<64;++bits){
        bool admitted=bits&1, court=bits&2, local=bits&4, up=bits&8, stopped=bits&16, below=bits&32;
        unsigned s=Restore(f,admitted,court);
        unsigned clean=admitted&&f<64?f:0;
        if(!(clean&2))clean&=15;
        if(!court||(clean&20)==20)clean&=~20u;
        assert(s==clean&&Restore(s,admitted,court)==s);
        for(auto a:{Use::None,Use::Up,Use::Down,Use::Hold,Use::TakeCard,Use::Locked,
                    Use::TakeAntenna,Use::Descend,Use::Ascend,Use::TakeSix}){
            unsigned next=Next(a,f,admitted&&court,local,up,stopped,below);
            bool allowed=admitted&&court&&local&&f==clean&&up==bool(f&4)&&below==bool(f&16);
            unsigned expected=f;
            if(allowed&&below){
                if(a==Use::Ascend)expected=f&~16u;
                if(a==Use::TakeSix)expected=f|32;
            }else if(allowed&&up){
                if(a==Use::Down)expected=f&~4u;
                if(a==Use::TakeCard)expected=f|2;
            }else if(allowed){
                if(a==Use::Up)expected=f|4;
                if(a==Use::Hold&&stopped)expected=f|1;
                if(a==Use::TakeAntenna)expected=f|8;
                if(a==Use::Descend&&(f&2))expected=f|16;
            }
            assert(next==expected);
        }
        CodecExpansion::Evidence e;
        e.atCourt=court;e.works=local;e.worksRoof=up;e.card5=Has(s,Card);e.hold=Has(s,Parked);
        e.basement=below;e.antenna=Has(s,Antenna);e.card6=Has(s,Six);
        using C=CodecExpansion::Context;
        auto c=CodecExpansion::Select(e);
        if(local&&court){
            assert(c==(below?(!e.antenna?C::Static:e.card6?C::ReturnLift:C::RecordsRoom):
                up?(e.card5?C::Carry:C::Store):e.card6?C::Six:e.card5?C::Lobby:e.hold?C::Held:C::Works));
            const auto& r=CodecExpansion::Read(c);assert(*r.Id&&*r.Resistance&&*r.Command);
        }else assert(c<C::Works);
    }
    for(unsigned f=0;f<256;++f)for(bool court:{false,true})for(bool admitted:{false,true}){
        const unsigned clean=Restore(f,admitted,court);
        assert(Restore(clean,admitted,court)==clean);
        if(Has(clean,OnSecond))assert(admitted&&court&&Has(clean,Card)&&Has(clean,Six)&&!Has(clean,OnRoof)&&!Has(clean,Below));
        if(f>=128)assert(clean==0);
    }
    for(unsigned f=0;f<128;++f){
        const bool legal=Restore(f,true,true)==f&&Has(f,Card)&&Has(f,Six)&&!(f&unsigned(OnRoof|Below));
        const bool second=Has(f,OnSecond);
        auto next=Next(second?Use::From2F:Use::To2F,f,true,true,false,false,false,second);
        assert(next==(legal?(f^OnSecond):f));
        if(legal)for(bool saved:{false,true}){
            unsigned live=f;bool moved=false;
            assert(Travel(live,next,[&]{moved=true;return true;},[&]{return saved;},[&]{moved=false;})==saved);
            assert(live==(saved?next:f)&&moved==saved);
        }
        if(second)assert(Next(Use::Up,f,true,true,false,false,false,true)==f);
    }
    static_assert(Second(42500,0,289)&&!Second(42500,0,589)&&!Ground(42500,0,289));
    for(unsigned i=0;i<32;++i)
        assert(Reveal(i&1,i&2,i&4,i&8,i&16)==(i==28));
    for(unsigned start=0;start<64;++start)for(unsigned diff:{4u,16u,20u,32u})
    for(bool move:{true,false})for(bool save:{true,false}){
        const unsigned next=start^diff;
        const bool legal=(diff==4||diff==16)&&Restore(start,true,true)==start&&Restore(next,true,true)==next;
        unsigned live=start,disk=start;int undo=0,writes=0;
        bool moved=false;
        const bool ok=Travel(live,next,[&]{moved=move;return move;},
            [&]{++writes;assert(moved&&live==next);if(save)disk=live;return save;},
            [&]{++undo;moved=false;});
        assert(ok==(legal&&move&&save)&&ok==moved&&writes==int(legal&&move)&&undo==int(legal&&move&&!save));
        assert(live==disk&&live==(ok?next:start));
    }
    for(unsigned start:{0u,18u,26u}){
        unsigned f=start;
        const auto action=start?Use::TakeSix:Use::TakeAntenna;
        const auto next=Next(action,start,true,true,false,false,start!=0);
        assert(next==(start?start|32u:8u));
        bool owned=false;
        auto take=[&](bool saved){
            return InventoryRules::DurableAward(owned,[&]{if(owned)return false;owned=true;return true;},
                [&]{return Keycards::Commit(f,next,[&]{return saved;});});
        };
        using R=InventoryRules::AwardResult;
        assert(take(false)==R::SaveFailed&&!owned&&f==start);
        assert(take(true)==R::Committed&&owned&&Restore(f,true,true)==next);
        assert(take(true)==R::Rejected&&f==next);
        if(start)assert(Next(Use::Ascend,f,true,true,false,false,true)==(next&~16u));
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
enum class Route { Direct, Drain, Any, NorthRoof, SouthRoof, NorthBasement, SouthBasement };
static bool path(Point from,Point to,Route route,bool card,int machine,int closedExit=0){
    const bool roof=route==Route::NorthRoof||route==Route::SouthRoof;
    const bool below=route==Route::NorthBasement||route==Route::SouthBasement;
    auto floor=below?BasementFloor:roof?RoofFloor:GroundFloor;
    auto valid=[&](Point p){
        if(std::abs(p.X-floor.X)>floor.W/2||std::abs(p.Y)>floor.D/2)return false;
        auto hit=[&](Rect r){return std::abs(p.X-r.X)<=r.W/2+35&&std::abs(p.Y-r.Y)<=r.D/2+35;};
        if(below){
            for(auto w:BasementWalls)if(hit(w))return false;
            if(hit(Console(ToFirst))||hit(Console(CardSixBox))||hit(Console(ContactDesk)))return false;
            if(closedExit==1&&hit({36000,-300,320,40}))return false;
            if(closedExit==2&&hit({36500,-680,40,360}))return false;
            if(p.X>=36900&&p.X<=38220&&(route==Route::NorthBasement?p.Y<0:p.Y>0))return false;
            return true;
        }
        if(hit(Console(Departure(roof))))return false;
        if(roof){
            for(auto w:RoofWalls)if(hit(w))return false;
            if(hit(Console(Locker)))return false;
            if(p.X>=38960&&p.X<=40040&&(route==Route::NorthRoof?p.Y<0:p.Y>0))return false;
        }else{
            for(auto w:GroundWalls)if(hit(w))return false;
            if(hit(Console(RadioBox))||hit(Console(ToBasement)))return false;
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
    constexpr Point AerialPad{35380,-680},BasementPad{39100,-500},RecordsPad{36000,320},ExitPad{38400,560};
    static_assert(Basement(39100,-300,-611)&&!Ground(39100,-300,-611)&&!Upstairs(39100,-300,-611));
    static_assert(!Basement(39100,-300,-11)&&!Basement(39100,-300,589));
    for(auto r:{Route::NorthBasement,Route::SouthBasement}){
        assert(path(BasementArrival,RecordsPad,r,true,0));
        // Isolate each local exit in the 10/29 blockout. No one-way trap.
        assert(path(ContactMark,{36640,-680},r,true,0,1));
        assert(path(ContactMark,RecordsPad,r,true,0,2));
        assert(path(RecordsPad,ExitPad,r,true,0)&&path(BasementArrival,ExitPad,r,true,0));
    }
    for(auto r:{Route::NorthRoof,Route::SouthRoof}){
        assert(path(Landing(true),Store,r,false,0)&&path(Store,DownPad,r,true,0));
        assert(path(Landing(true),DownPad,r,false,0)); // Leaving without Card 5 is legal.
    }
    for(int x=West;x<=East;x+=100){
        assert(path(MouthPoint,UpPad,Route::Drain,false,x));
        assert(path(MouthPoint,AerialPad,Route::Drain,false,x)&&path(AerialPad,UpPad,Route::Drain,false,x));
        assert(path(Landing(false),MouthPoint,Route::Drain,false,x));
        assert(path(Landing(false),UpPad,Route::Any,false,x)); // Retry without a card.
    }
    for(int x:{West,36100,East}){
        assert(path(MouthPoint,Scale,Route::Direct,false,x));
        assert(path(Scale,UpPad,Route::Direct,false,x));
        assert(path(Landing(false),MouthPoint,Route::Direct,true,x));
        assert(!path(Landing(false),Lobby,Route::Any,false,x));
        assert(!path(Landing(false),BasementPad,Route::Any,false,x));
        assert(path(Landing(false),BasementPad,Route::Any,true,x));
        assert(path(Landing(false),Lobby,Route::Any,true,x)&&path(Lobby,UpPad,Route::Any,true,x));
    }
    assert(!path(MouthPoint,UpPad,Route::Direct,false,35700));
    // Independently flood both 2F service walks and the return landing.
    for(bool north:{false,true}){
        auto valid=[&](Point p){
            if(p.X<=SecondStart||p.X>=SecondEnd||std::abs(p.Y)>=1000)return false;
            auto hit=[&](Rect r){return std::abs(p.X-r.X)<=r.W/2+35&&std::abs(p.Y-r.Y)<=r.D/2+35;};
            for(auto w:SecondWalls)if(hit(w))return false;
            // Conservative actor footprint, even before any rescue is made.
            for(auto s:RescueRank::Sites)if(s.Z==SecondZ-11&&hit({s.X,s.Y,70,70}))return false;
            if(hit(Console(SecondReturn))||hit(Console(FireSector::Vent))||hit(Console(FireTrooper::Console))||hit(Console(FireTrooper::Reserve))||hit(Console(LateContact::Scientist))||hit(Console(LateContact::EastLink))||hit({FireTrooper::Actor.X,FireTrooper::Actor.Y,86,86}))return false;
            if(hit(Console(Brad::Console))||hit(Console(Brad::Reserve)))return false;
            for(auto p:Brad::Unit)if(hit({p.X,p.Y,100,100}))return false;
            for(auto r:Brad::Lane)if(hit(r))return false;
            for(auto p:{DesertTwo::CompassSite,DesertTwo::NorthSite,DesertTwo::SouthSite,DesertTwo::Threshold})if(hit(Console(p)))return false;
            if(p.X>53100&&p.X<55500&&(north?p.Y<0:p.Y>0))return false;
            for(auto p:{Flooded::GearSite,Flooded::RefugeSite,Flooded::ExitSite})if(hit(Console(p)))return false;
            for(auto r:Flooded::WetZones)if(hit(r))return false;
            for(auto p:{Duck::Console,Duck::Reserve,TX55::Chart})if(hit(Console(p)))return false;
            for(auto p:TX55::Stations)if(hit(Console(p)))return false;
            for(auto p:{EscapeRehearsal::StartStation,EscapeRehearsal::North,EscapeRehearsal::South,EscapeRehearsal::Finish})if(hit(Console(p)))return false;
            if(hit(EscapeRehearsal::FinalCover)||hit(Console(EscapeRehearsal::FinalReserve)))return false;
            if(p.X>74300&&p.X<76100&&(north?p.Y<0:p.Y>0))return false;
            // Force independent wet-zone bypasses, but allow crossing the dry refuge itself.
            if(((p.X>59400&&p.X<60200)||(p.X>60800&&p.X<62600))&&(north?p.Y<0:p.Y>0))return false;
            // Both edge routes must remain valid even if both sectors are excluded.
            if(hit(FireSector::North)||hit(FireSector::South))return false;
            if(((p.X>43100&&p.X<44300)||(p.X>=46200&&p.X<=47400))&&(north?p.Y<0:p.Y>0))return false;
            return true;
        };
        auto reach=[&](Point start,Point end){
            std::queue<Point> q; q.push(start);
            std::vector<bool> seen((SecondFloor.W/20+1)*101);
            while(!q.empty()){auto p=q.front();q.pop();if(!valid(p))continue;
                if(p.X==end.X&&p.Y==end.Y)return true;
                const auto i=((p.X-SecondStart)/20)*101+(p.Y+1000)/20;
                if(seen.at(i))continue;
                seen[i]=true;
                q.push({p.X+20,p.Y});q.push({p.X-20,p.Y});q.push({p.X,p.Y+20});q.push({p.X,p.Y-20});
            }return false;
        };
        // All points on a common 20cm grid; return interaction pad is clear.
        assert(reach({42500,0},{45300,0}));
        assert(reach({42500,0},{45400,540}));
        assert(reach(LateContact::EastArrival,{42800,540}));
        assert(reach(LateContact::EastArrival,{42500,-460}));
        assert(reach(LateContact::EastArrival,{45400,540}));
        assert(reach({45300,0},{42500,-460}));
        assert(reach({42500,0},FireSector::EastRefuge));
        assert(reach(FireSector::EastRefuge,{42500,-460}));
        assert(reach({42500,0},{46000,680}));
        assert(reach({42500,0},{45900,240}));
        assert(reach({42500,0},{47600,north?800:-800}));
        assert(reach({42500,0},{48600,-500}));
        assert(reach({42500,0},{48600,500}));
        assert(reach({48600,0},{51500,0}));
        assert(reach({51500,0},{42500,-460}));
        assert(reach({51500,0},{52400,-500}));
        // Both opened-card routes still reach and leave each new optional site.
        // Approach points are 160 cm from the prisoner centre, within E/X reach.
        for(auto s:RescueRank::Sites)if(s.Id>=10){
            const Point approach{s.X,s.Y+(s.Y>0?-160:160)};
            assert(!Flooded::Wet(s.X,s.Y,s.Z)&&!Flooded::Wet(approach.X,approach.Y,s.Z));
            assert(reach({51500,0},approach)&&reach(approach,{42500,-460}));
        }
        assert(reach({51500,0},{54500,north?540:-540}));
        assert(reach({51500,0},{58400,160}));
        assert(reach({58400,160},{42500,-460}));
        assert(reach({58400,160},{59200,-500}));
        // The independent south-lane flood cannot end on the north half of the refuge.
        const Point refuge{60400,north?160:-160};
        assert(reach({58400,160},refuge));
        assert(reach(refuge,{63400,160}));
        assert(reach({63400,160},{42500,-460}));
        assert(reach({63400,160},Duck::Anchor));
        assert(reach(Duck::Anchor,{65200,-500})&&reach(Duck::Anchor,{65200,500}));
        assert(reach(Duck::Anchor,{66800,-440})&&reach(Duck::Anchor,{66800,440}));
        assert(reach({68200,0},{63400,160}));
        assert(reach({68200,0},TX55::Anchor));
        assert(reach(TX55::Anchor,{69000,-500}));
        assert(reach(TX55::Anchor,{70600,540})&&reach(TX55::Anchor,{71400,-540}));
        assert(reach({70600,540},{72200,160})&&reach({71400,-540},{72200,160}));
        assert(reach({72200,160},{63400,160}));
        assert(reach({72200,160},EscapeRehearsal::Anchor));
        assert(reach(EscapeRehearsal::Anchor,{73400,-500})&&reach(EscapeRehearsal::Anchor,{73400,500}));
        assert(reach(EscapeRehearsal::Anchor,{74000,north?500:-500}));
        const Point routeMarker{75200,north?540:-540};
        assert(reach(EscapeRehearsal::Anchor,routeMarker));
        assert(reach(routeMarker,{78200,160}));
        assert(reach({78200,160},{63400,160}));
        for(auto pad:{LateCampaign::BradPad,LateCampaign::SurveyPad,LateCampaign::AirKitPad,LateCampaign::RefugePad,LateCampaign::ExitPad}){
            assert(reach({42500,0},pad)&&reach(pad,{42500,-460}));
        }
    }
    static_assert(Ground(38200,200,-11)&&!Upstairs(38200,200,-11));
    static_assert(Upstairs(38200,200,589)&&!Ground(38200,200,589));
    static_assert(!District(38200,200,280)&&!District(41100,500,-11));
    int parts=0;
    auto draw=[&](Foundry::Finish f,double,double,double,double w,double d,double h,double=0,double=0){
        assert(f<Foundry::Count&&w>0&&d>0&&h>0);++parts;
    };
    B2WorksArt::Machine(draw);B2WorksArt::Blade(draw);
    B2WorksArt::Deck(draw,false);B2WorksArt::Deck(draw,true);B2WorksArt::LowerDeck(draw);B2WorksArt::Pumps(draw);
    assert(parts>300);
}
static void thermal(){
    namespace F=FireSector;
    using F::Phase;
    static_assert(F::InSector(true,46800,400,289)&&!F::InSector(false,46800,400,289));
    static_assert(!F::InSector(true,46800,400,-11)&&!F::InSector(true,46800,800,289));
    for(int hz:{30,60,120}){
        F::Cycle c;const double dt=1./hz;
        assert(!c.Redirect());
        assert(!c.Step(dt,true,46000,0,289)&&c.Enabled);
        assert(c.Redirect()&&!c.NextNorth&&!c.Redirect());
        auto advance=[&](Phase goal,double x,double y){
            for(int i=0;i<hz*15&&c.At!=goal;++i)assert(!c.Step(dt,true,x,y,289));
            assert(c.At==goal);
        };
        advance(Phase::Warning,46000,0);assert(!c.IsNorth&&!c.Redirect());
        advance(Phase::Hot,46000,0);assert(!c.Redirect());
        // An exposure shorter than the contact interval cannot harm.
        for(int i=0;i<hz/2;++i)assert(!c.Step(dt,true,46800,-400,289));
        assert(!c.Step(dt,true,46800,-800,289)&&c.Exposure==0.);
        int hits=0;
        for(int i=0;i<hz&&c.At==Phase::Hot;++i)hits+=c.Step(dt,true,46800,-400,289);
        assert(hits==1);
        assert(!c.Step(dt,true,46800,400,289)&&c.Exposure==0.);
        advance(Phase::Cooling,46000,0);
        assert(c.Redirect()&&!c.NextNorth);
        assert(!c.Step(dt,false,42500,0,289)&&!c.Enabled&&c.At==Phase::Clear&&!c.Queued&&c.NextNorth);
        assert(!c.Step(dt,true,46000,0,289)); // fresh readable cycle after retreat or reload
        assert(!c.Step(30.,true,46800,400,289)&&c.At==Phase::Clear);
        assert(!c.Step(std::numeric_limits<double>::quiet_NaN(),true,46800,400,289));
        assert(!c.Step(dt,true,46800,400,589)&&!c.Enabled);
    }
}
int main(){
    states();motion();layout();thermal();
    std::puts("B2: four floors, lift circuits, Cards 5/6, both thermal edge routes and heat-state checks passed.");
}
