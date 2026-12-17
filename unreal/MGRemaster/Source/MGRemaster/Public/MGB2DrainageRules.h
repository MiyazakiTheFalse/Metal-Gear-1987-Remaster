#pragma once
#include "MGB2EntryRules.h"
#include <algorithm>
#include <cmath>

// Provisional UE plan in cm. Shared by world construction, radar and clearance tests.
namespace B2Drain {
struct Rect { int X,Y,W,D; };
struct Point { int X,Y; };
inline constexpr int Start=B2Entry::End, End=39600, RoofStart=37600, RoofEnd=41600;
inline constexpr int Rise=600, West=35200, East=37000, Gate=38600;
inline constexpr Point Desk{West,660}, Call{38200,520}, Arrival{38200,200}, Locker{41100,500};
// The two room-specific radio entries describe different directions.
inline constexpr Point SouthCall{40320,-820}, SouthArrival{38200,-300};
constexpr Point Departure(bool onRoof){return onRoof?SouthCall:Call;}
constexpr Point Landing(bool onRoof){return onRoof?Arrival:SouthArrival;}
inline constexpr Rect GroundFloor{36900,0,5400,2000}, RoofFloor{39600,0,4000,2000};
// The short equipment recess branches from the drain before the lift junction.
inline constexpr Point RadioBox{35380,-810}, ToBasement{39100,-620};
inline constexpr Point BasementArrival{39100,-300}, ToFirst{38400,680}, CardSixBox{36000,440};
// 10/29 is a two-exit space. Its contact mark is reserved, never a trigger.
inline constexpr Point ContactMark{36000,-660}, ContactDesk{35740,-680};
inline constexpr Rect PumpIsland{37600,0,1140,740};
inline constexpr Rect BasementFloor{37600,0,4000,2000};
inline constexpr Rect BasementWalls[]={
    {35600,0,40,2000},{39600,0,40,2000},{37600,-980,4000,40},{37600,980,4000,40},
    PumpIsland,{36500,-910,40,100},{36500,-350,40,300},{36500,580,40,760},
    {35720,-300,240,40},{36330,-300,340,40},
    {38700,220,40,880},{36940,790,40,340},{38000,-750,40,420}
};
inline constexpr Rect GroundWalls[]={
    {Start,-600,40,800},{Start,600,40,800},
    {36900,-980,5400,40},{36900,980,5400,40},{End,0,40,2000},
    // Three passing bays above the lane, continuous drain walk below.
    {34740,590,120,740},{35700,590,200,740},{36500,590,200,740},{37400,590,200,740},
    {36100,-240,2800,40},{35100,-780,140,360},{35600,-780,40,360},{36100,-450,140,380},{37100,-780,140,360},
    {Gate,-600,48,800},{Gate,600,48,800}
};
inline constexpr Rect RoofWalls[]={
    {RoofStart,0,40,2000},{RoofEnd,0,40,2000},
    {39600,-980,4000,40},{39600,980,4000,40},
    {39500,0,1000,720},{40600,-580,40,760},{40600,580,40,760}
};
inline constexpr Rect Shutter{Gate,0,48,400};
// 2F is a separate east-wing blockout, reached only by a manual lift.
inline constexpr int SecondZ=300, SecondStart=42200, SecondEnd=78600;
inline constexpr Point ToSecond{39100,620}, SecondArrival{42500,0}, SecondReturn{42500,-600}, SecondLookout{45300,0};
inline constexpr Point CardSevenSite{51500,0},CardEightSite{68150,0};
inline constexpr int DoorSevenX=52000,DoorEightX=68600;
inline constexpr Rect SecondFloor{60400,0,36400,2000};
inline constexpr Rect SecondWalls[]={
    {SecondStart,0,40,2000},{SecondEnd,0,40,2000},
    {60400,-980,36400,40},{60400,980,36400,40},
    {43700,0,1000,760},{44800,-650,40,660},{44800,650,40,660},
    {46800,0,500,220},
    {48200,-750,40,500},{48200,750,40,500},
    {49800,0,700,420},{50900,0,280,420},
    {52000,-750,40,500},{52000,750,40,500},
    {54300,0,2400,680},{56000,500,400,420},{56800,-500,400,420},
    {57900,-750,40,500},{57900,750,40,500},
    {58800,-750,40,500},{58800,750,40,500},
    {64800,-750,40,500},{64800,750,40,500},
    {66100,0,500,320},{67600,0,300,260},
    {68600,-750,40,500},{68600,750,40,500},
    {71000,0,1400,760},
    {73000,-750,40,500},{73000,750,40,500},
    {75200,0,1800,680},{76800,-300,400,480},{77300,300,400,480}
};
constexpr Rect Console(Point p){return {p.X,p.Y,70,70};}
constexpr bool Ground(double x,double y,double z){
    return B2Entry::Level(z)&&x>=Start&&x<End&&y>-1000&&y<1000;
}
constexpr bool Upstairs(double x,double y,double z){
    return B2Entry::Level(z-Rise)&&x>RoofStart&&x<RoofEnd&&y>-1000&&y<1000;
}
constexpr bool Basement(double x,double y,double z){
    return B2Entry::Level(z+Rise)&&x>35600&&x<End&&y>-1000&&y<1000;
}
constexpr bool Second(double x,double y,double z){return B2Entry::Level(z-SecondZ)&&x>SecondStart&&x<SecondEnd&&y>-1000&&y<1000;}
constexpr bool District(double x,double y,double z){return Ground(x,y,z)||Upstairs(x,y,z)||Basement(x,y,z)||Second(x,y,z);}
constexpr bool Mouth(double x,double y,double z){
    return Ground(x,y,z)&&x>=Start&&x<34800&&y>-190&&y<190;
}
constexpr bool Reveal(bool seen,bool parked,bool safe,bool facing,bool visible){
    return !seen&&!parked&&safe&&facing&&visible;
}
enum Bit : unsigned { Parked=1, Card=2, OnRoof=4, Antenna=8, Below=16, Six=32, OnSecond=64 };
constexpr bool Has(unsigned flags,Bit b){return (flags&b)!=0;}
constexpr unsigned Restore(unsigned saved,bool admitted,bool atCourt){
    if(!admitted||(saved&~127u))return 0;
    // Invalid floor combinations cannot move a checkpoint or confer a later card.
    if(!Has(saved,Card))saved&=~unsigned(Below|Six|OnSecond);
    if(!Has(saved,Six))saved&=~unsigned(OnSecond);
    const unsigned floors=saved&unsigned(OnRoof|Below|OnSecond);
    if(!atCourt||(floors&&(floors&(floors-1u))))saved&=~unsigned(OnRoof|Below|OnSecond);
    return saved;
}
enum class Use { None, Hold, Up, Down, TakeCard, Locked, TakeAntenna, Descend, Ascend, TakeSix, To2F, From2F, LockedSix, VentHeat, FireTrial, FireReserve, BradTrial, BradReserve, SurveyCompass, SurveyNorth, SurveySouth, SurveyThreshold, WaterGear, WaterRefuge, WaterExit, DuckStart, DuckReserve, DuckRescueA, DuckRescueB, TxChart, TxNorth, TxSouth, TxEast, EscapeStart, EscapeNorth, EscapeSouth, EscapeFinish, TakeSeven, TakeEight, LockedSeven, LockedEight, TxDisable, FinalReserve };
constexpr bool Allowed(Use action,unsigned flags,bool admitted,bool local,bool up,bool atStop,bool below=false,bool second=false){
    if(!admitted||!local||Restore(flags,true,true)!=flags||up!=Has(flags,OnRoof))return false;
    if(below!=Has(flags,Below)||second!=Has(flags,OnSecond))return false;
    if(second)return action==Use::From2F;
    if(below)return action==Use::Ascend||(action==Use::TakeSix&&!Has(flags,Six));
    switch(action){
    case Use::To2F:return !up&&Has(flags,Six);
    case Use::TakeAntenna:return !up&&!Has(flags,Antenna);
    case Use::Descend:return !up&&Has(flags,Card);
    case Use::Hold:return !up&&!Has(flags,Parked)&&atStop;
    case Use::Up:return !up;
    case Use::Down:return up;
    case Use::TakeCard:return up&&!Has(flags,Card);
    default:return false;
    }
}
constexpr unsigned Next(Use action,unsigned flags,bool admitted,bool local,bool up,bool atStop,bool below=false,bool second=false){
    if(!Allowed(action,flags,admitted,local,up,atStop,below,second))return flags;
    if(action==Use::To2F||action==Use::From2F)return flags^OnSecond;
    if(action==Use::TakeAntenna)return flags|Antenna;
    if(action==Use::TakeSix)return flags|Six;
    if(action==Use::Descend||action==Use::Ascend)return flags^Below;
    if(action==Use::Hold)return flags|Parked;
    if(action==Use::TakeCard)return flags|Card;
    return flags^OnRoof;
}
// The lift changes the actor first. The checkpoint must see the new floor.
// A failed write restores both the actor and the old flags.
template<class Move,class Save,class Undo>
bool Travel(unsigned& flags,unsigned next,Move move,Save save,Undo undo){
    const unsigned diff=flags^next;
    if((diff!=OnRoof&&diff!=Below&&diff!=OnSecond)||flags!=Restore(flags,true,true)||next!=Restore(next,true,true)||!move())return false;
    const unsigned old=flags;
    flags=next;
    if(save())return true;
    flags=old;
    undo();
    return false;
}

enum class Phase { Idle, WarnWest, Advance, Weigh, WarnEast, Reverse, Rest, Held };
inline constexpr double Warning=1.6, Dwell=2.4, Speed=360., HalfLength=200., HalfWidth=170.;
struct Cycle {
    Phase At=Phase::Idle;
    double X=East, Left=0.;
    bool Westbound=true;
    void Park(){At=Phase::Held;X=West;Left=0.;}
    bool OnScale()const{return At==Phase::Weigh&&X==West;}
    bool Moving()const{return At==Phase::Advance||At==Phase::Reverse;}
    void Warn(bool west){Westbound=west;At=west?Phase::WarnWest:Phase::WarnEast;Left=Warning;}
    // Conservative swept hull, including the visible front lip. Resolve contact
    // by yielding with a fresh warning. Never move through or push the pawn.
    bool Blocked(double next,double px,double py,double radius)const{
        return std::abs(py)<=HalfWidth+radius &&
            px>=std::min(next,X)-HalfLength-radius&&px<=std::max(next,X)+HalfLength+radius &&
            (Westbound?px<X:px>X);
    }
    void Step(double dt,bool active,double px,double py,double radius){
        if(At==Phase::Held)return;
        if(!active){At=Phase::Idle;Left=0.;return;}
        if(!std::isfinite(dt)||dt<=0.||!std::isfinite(px)||!std::isfinite(py)||
           !std::isfinite(radius)||radius<=0.)return;
        // Hitches cannot swallow a warning or an interaction window.
        dt=std::min(dt,.1);
        if(At==Phase::Idle){Warn(Westbound);return;}
        if(!Moving()){
            Left=std::max(0.,Left-dt);
            if(Left>1.e-8)return;
            if(At==Phase::Weigh)Warn(false);
            else if(At==Phase::Rest)Warn(true);
            else At=Westbound?Phase::Advance:Phase::Reverse;
            return;
        }
        const double next=std::clamp(X+(Westbound?-1.:1.)*dt*Speed,double(West),double(East));
        if(Blocked(next,px,py,radius)){Warn(!Westbound);return;}
        X=next;
        if((Westbound&&X==West)||(!Westbound&&X==East)){
            At=Westbound?Phase::Weigh:Phase::Rest;
            Left=Dwell;
        }
    }
};
}
