#pragma once
#include <cmath>
namespace Utility {
constexpr double Period=6.,Live=3.5;
inline bool BeamLive(double time){return std::isfinite(time)&&time>=0.&&std::fmod(time,Period)<Live;}
inline bool Trip(double x0,double y0,double z0,double x1,double y1,double z1,double t0,double t1,bool powered){
    if(!powered||t1<t0||x0==x1||(x0<13880.)==(x1<13880.))return false;
    const double a=(13880.-x0)/(x1-x0);
    const double y=y0+a*(y1-y0),z=z0+a*(z1-z0);
    return y>-340.&&y<340.&&z>-110.&&z<110.&&BeamLive(t0+a*(t1-t0));
}
constexpr bool Floor(double x,double y,double z){return x>13100&&x<13700&&y>-340&&y<340&&z>-110&&z<110;}
constexpr bool Passage(double x,double y,double z){return x>12820&&x<14180&&y>-1880&&y<-1000&&z>-110&&z<110;}
struct Exposure {
    double Left=.6;
    bool Inside=false;
    bool Step(double dt,bool active){
        if(!active){Inside=false;Left=.6;return false;}
        if(!Inside){Inside=true;Left=.6;return false;}
        if(!std::isfinite(dt)||dt<=0.)return false;
        Left-=dt;if(Left>0.)return false;
        Left=.85;return true;
    }
};
}
