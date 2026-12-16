#pragma once
#include <algorithm>
#include <cmath>
namespace Ventilation {
// All coordinates in cm. Two entrances inside the same Card 1/2 district.
struct Point{int X,Y;};
struct Block{int X,Y,W,D,H;};
inline constexpr Point Mask{-6980,-650}, Vent{-5680,-1160}, Ration{-6200,-1960};
inline constexpr Point WestDoor{-6700,-1000}, EastDoor{-5850,-1000};
inline constexpr Block Blocks[]={
    {-7100,-1600,40,1200,380},{-5300,-1600,40,1200,380},
    {-6200,-2200,1800,40,380},
    {-6250,-1260,40,520,380}, // separate clean-air vestibules; shortcut crosses gas
    {-6470,-1450,260,200,220},{-5700,-1750,180,220,145},
    {-6800,-1880,180,160,145}
};
constexpr bool InWing(double x,double y){return x>-7100&&x<-5300&&y<-1000&&y>-2200;}
constexpr bool InGas(double x,double y){return InWing(x,y)&&y<-1340;}
// Brief grace and discrete damage pulses. Leaving, equipping protection or
// isolating ventilation clears exposure; no delayed damage in the refuge.
inline float Step(float& exposure,float dt,bool unprotected){
    if(!unprotected){exposure=0;return 0;}
    if(!std::isfinite(dt)||dt<=0)return 0;
    exposure+=std::min(dt,.1f);
    if(exposure<1.25f)return 0;
    exposure-=.5f;
    return 4.f;
}
}
