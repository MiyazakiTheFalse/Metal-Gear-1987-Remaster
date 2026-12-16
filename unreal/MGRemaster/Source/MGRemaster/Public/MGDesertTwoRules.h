#pragma once
#include "MGB2DrainageRules.h"
#include <cmath>
namespace DesertTwo {
using B2Drain::Point;
inline constexpr int Start=52000;
inline constexpr Point CompassSite{52400,-650}, NorthSite{54500,680}, SouthSite{54500,-680}, Threshold{58400,0};
constexpr bool Local(double x,double y,double z){return x>=Start&&B2Drain::Second(x,y,z);}
// Level convention: +X east, +Y north. No waypoint or route recommendation.
inline int Bearing(double yaw){
    if(!std::isfinite(yaw))return -1;
    double a=std::fmod(yaw,360.);if(a<0)a+=360.;
    return int(std::floor((a+22.5)/45.))%8;
}
}
