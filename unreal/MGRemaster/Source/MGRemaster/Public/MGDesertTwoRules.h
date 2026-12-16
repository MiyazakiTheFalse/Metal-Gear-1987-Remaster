#pragma once
#include "MGB2DrainageRules.h"
#include <cmath>
namespace DesertTwo {
using B2Drain::Point;
inline constexpr int Start=52000;
inline constexpr Point CompassSite{52400,-650}, NorthSite{54500,680}, SouthSite{54500,-680}, Threshold{58400,0};
enum Bit : unsigned { Compass=1, North=2, South=4, Arrival=8 };
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr unsigned Restore(unsigned raw,bool admitted,unsigned works){return admitted&&B2Drain::Has(works,B2Drain::Card)&&B2Drain::Has(works,B2Drain::Six)&&!(raw&~15u)?raw:0;}
constexpr unsigned Mark(unsigned s,Bit b,bool local,bool admitted,unsigned works){return local&&admitted&&B2Drain::Has(works,B2Drain::Card)&&B2Drain::Has(works,B2Drain::Six)&&Restore(s,admitted,works)==s&&(b==Compass||b==North||b==South||b==Arrival)?s|unsigned(b):s;}
constexpr bool Local(double x,double y,double z){return x>=Start&&x<58800&&B2Drain::Second(x,y,z);}
// Level convention: +X east, +Y north. No waypoint or route recommendation.
inline int Bearing(double yaw){
    if(!std::isfinite(yaw))return -1;
    double a=std::fmod(yaw,360.);if(a<0)a+=360.;
    return int(std::floor((a+22.5)/45.))%8;
}
}
