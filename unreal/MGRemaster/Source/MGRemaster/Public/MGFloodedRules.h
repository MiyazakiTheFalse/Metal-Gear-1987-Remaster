#pragma once
#include "MGB2DrainageRules.h"
#include <algorithm>
#include <array>
#include <cmath>
namespace Flooded {
using B2Drain::Point;using B2Drain::Rect;
inline constexpr int Start=58800;
inline constexpr Point GearSite{59200,-650},RefugeSite{60400,0},ExitSite{63400,0};
inline constexpr Rect WetZones[]={{59800,0,800,1200},{61700,0,1800,1200}};
inline constexpr double BaseSeconds=14.,GearSeconds=36.,DamageInterval=1.,SlowSpeed=85.;
enum Bit:unsigned{Gear=1,Refuge=2,Exit=4};
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr bool Local(double x,double y,double z){return x>=Start&&x<64800&&B2Drain::Second(x,y,z);}
constexpr bool Inside(Rect r,double x,double y){return x>=r.X-r.W/2.&&x<=r.X+r.W/2.&&y>=r.Y-r.D/2.&&y<=r.Y+r.D/2.;}
constexpr bool Wet(double x,double y,double z){return Local(x,y,z)&&(Inside(WetZones[0],x,y)||Inside(WetZones[1],x,y));}
// Flat painted route markings are derived from the same rectangles as the air rule.
// Dimensions are centimetres, relative to the visible wet surface centre.
struct CrossingMark{int X,Y,W,D;bool DryEdge;};
constexpr std::array<CrossingMark,4> CrossingMarks(int width,int depth){
    return {{{0,-depth/2-28,width,24,true},{0,depth/2+28,width,24,true},
             {-width/2-12,0,20,depth,false},{width/2+12,0,20,depth,false}}};
}
constexpr unsigned Restore(unsigned s,bool admitted,unsigned works){return admitted&&B2Drain::Has(works,B2Drain::Card)&&B2Drain::Has(works,B2Drain::Six)&&!(s&~7u)?s:0;}
constexpr unsigned Mark(unsigned s,Bit b,bool admitted,unsigned works,bool local,bool dry){
    return admitted&&local&&dry&&B2Drain::Has(works,B2Drain::Card)&&B2Drain::Has(works,B2Drain::Six)&&Restore(s,admitted,works)==s&&(b==Gear||b==Refuge||b==Exit)?s|unsigned(b):s;
}
constexpr bool SafeRestore(unsigned s,double x,double y,double z){
    return Local(x,y,z)&&!Wet(x,y,z)&&
        ((Has(s,Refuge)&&Inside({60400,0,500,800},x,y))||(Has(s,Exit)&&Inside({63400,0,600,800},x,y)));
}
constexpr double Capacity(bool equipped){return equipped?GearSeconds:BaseSeconds;}
struct Breath {
    double Remaining=1.,Exhausted=0.;
    void Reset(){Remaining=1.;Exhausted=0.;}
    bool Step(double dt,bool local,bool wet,bool equipped){
        if(!local||!wet){Reset();return false;}
        if(!std::isfinite(dt)||dt<=0.)return false;
        dt=std::min(dt,.1);
        const double old=Remaining,cap=Capacity(equipped);
        Remaining=std::max(0.,old-dt/cap);
        if(Remaining>1.e-8){Exhausted=0.;return false;}
        Remaining=0.;Exhausted+=std::max(0.,dt-old*cap);
        if(Exhausted+1.e-8<DamageInterval)return false;
        Exhausted=0.;return true;
    }
};
static_assert((WetZones[0].W+100)/SlowSpeed<BaseSeconds);
static_assert((WetZones[1].W+100)/SlowSpeed<GearSeconds);
}
