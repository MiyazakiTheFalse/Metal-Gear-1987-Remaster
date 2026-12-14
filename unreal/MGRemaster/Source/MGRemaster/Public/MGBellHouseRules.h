#pragma once
#include "MGOpeningRules.h"
#include <cmath>

// Original, optional service loop. Dimensions in cm. Every floor is a real
// walkable surface in the opening world, including the moving lift base.
namespace BellHouse {
using Block = Opening::Block;
using Point = Opening::Point;
inline constexpr int GroundZ=-100, Rise=500, LoftZ=GroundZ+Rise;
inline constexpr int StairCount=25, Tread=40, Riser=20, StairWidth=400;
inline constexpr int StairStart=1000, StairEnd=StairStart+StairCount*Tread;
inline constexpr int SecurityX=-5800, TransferX=-4800;
static_assert(StairCount*Riser==Rise && StairEnd==2000);
inline constexpr Point Desk{-7840,3320}, Car{-6800,2100};
inline constexpr int BrakeRange=1180, ShutterRange=1120;
inline constexpr int CarSize=600, LowerLip=Car.Y-CarSize/2, UpperLip=Car.Y+CarSize/2;
inline constexpr Block YardGate{-7200,1400,48,400,380};
inline constexpr Block CardGate{-5200,2820,48,440,380};
inline constexpr Block LowerGate{Car.X,LowerLip,CarSize,36,Rise};
inline constexpr Block UpperGate{Car.X,UpperLip,CarSize,36,380};
inline constexpr Block GroundSlab{-7650,1400,2500,800,80};
// Cut the shaft and flights out of the slab. No invisible floor above the car.
inline constexpr Block Decks[]={
    {-6025,3000,4250,1200,80},{-5180,2200,2560,400,80}
};
inline constexpr Block GroundWalls[]={
    {-8900,1400,40,800,380},{-6400,1400,40,800,380},
    {-7200,1100,40,200,380},{-7200,1700,40,200,380},
    {-8000,1800,1800,40,380},{-6450,1800,100,40,380},
    {-7890,1190,160,380,210},{-7500,1670,140,260,145},
    // Shaft sides, back below the upper exit, stair sides.
    {-7120,2100,40,600,880},{-6480,2100,40,600,880},{-6800,2420,600,40,500},
    {-6020,1500,40,1000,880},{-5580,1500,40,1000,880},
    {-5020,1500,40,1000,880},{-4580,1500,40,1000,880}
};
inline constexpr Block LoftWalls[]={
    {-8150,3000,40,1200,380},{-3900,2800,40,1600,380},{-6025,3600,4250,40,380},
    {-7625,2400,1050,40,380},{-6800,1780,600,40,380},
    {-6230,2000,460,40,380},{-5300,2000,600,40,380},{-4250,2000,700,40,380},
    // Filing room. Its open doorway faces the lift. The tall shelves make
    // the short way past the south end and longer back aisle feel different.
    {-7250,2550,40,300,380},{-7250,3375,40,450,380},
    {-6070,2940,240,320,225},{-5540,3330,180,200,145},
    {-5200,2300,40,600,380},{-5200,3320,40,560,380},
    {-4440,2720,180,360,210}
};
constexpr bool YardOpen(unsigned s){
    return Opening::Gate1(s) && Opening::Has(s,Opening::YardLink);
}
constexpr bool EastOpen(unsigned s){return Opening::Gate2(s);}
constexpr unsigned Release(unsigned s){
    return Opening::Gate1(s)?Opening::Acquire(s,Opening::YardLink):s;
}
constexpr bool InShaft(double x,double y){
    return x>Car.X-300 && x<Car.X+300 && y>LowerLip && y<UpperLip;
}
constexpr bool OnStair(double x,double y,int centre){
    return x>centre-StairWidth/2 && x<centre+StairWidth/2 && y>=StairStart && y<StairEnd;
}
constexpr bool Upstairs(double z){return z>=GroundZ+Rise/2;}
constexpr bool InsideCar(double x,double y){
    return x>=Car.X-245 && x<=Car.X+245 && y>=LowerLip+90 && y<=UpperLip-90;
}
constexpr bool OnLanding(double x,double y,bool top){
    const double d=top?y-UpperLip:LowerLip-y;
    return x>=Car.X-260 && x<=Car.X+260 && d>=0 && d<=185;
}
constexpr bool LevelFeet(double feet,bool top){
    const double error=feet-(top?LoftZ:GroundZ);
    return error>=-4. && error<=6.;
}

// Doors are derived solely from the car state. No open shaft on a remote
// call, an interrupted frame or an immediate second press.
enum class Action { None, Call, Ride, Busy };
struct Lift {
    static constexpr double Seconds=2.4;
    bool AtTop=false, Moving=false;
    double Elapsed=0.;
    constexpr bool Open(bool top) const {return !Moving && AtTop==top;}
    constexpr Action Request(bool top,bool inside,bool landing) const {
        if(!inside&&!landing)return Action::None;
        if(Moving)return Action::Busy;
        if(inside)return Open(top)?Action::Ride:Action::None;
        return Open(top)?Action::None:Action::Call;
    }
    constexpr bool Begin(Action action,bool clear){
        if(Moving||!clear||(action!=Action::Ride&&action!=Action::Call))return false;
        Moving=true;Elapsed=0.;return true;
    }
    constexpr double Height() const {
        const double t=Moving?Elapsed/Seconds:0.;
        const double ease=t*t*(3.-2.*t);
        return GroundZ+Rise*(AtTop?1.-ease:ease);
    }
    bool Step(double dt){
        if(!Moving||!std::isfinite(dt)||dt<=0.)return false;
        Elapsed+=dt;
        if(Elapsed+1.e-8<Seconds)return false;
        Moving=false;AtTop=!AtTop;Elapsed=0.;return true;
    }
};
}
