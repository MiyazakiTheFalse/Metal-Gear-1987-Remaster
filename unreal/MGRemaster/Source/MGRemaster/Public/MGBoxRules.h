#pragma once
#include <cmath>
namespace Cardboard {
constexpr bool Zone(double x,double y,double z){
    return (z>350&&z<550&&x>-8010&&x<-7510&&y>2500&&y<3100)||
        (z>-120&&z<80&&x>8570&&x<8900&&y>250&&y<800)||
        (z>-120&&z<80&&x>9020&&x<9350&&y>-800&&y<-250);
}
constexpr bool Concealed(bool active,bool plausible,bool settled,bool calm,double distance){
    return active&&plausible&&settled&&calm&&distance>180.;
}
constexpr bool CameraConcealed(bool active,bool plausible,bool settled,bool calm,bool tracked,double distance){
    return !tracked&&Concealed(active,plausible,settled,calm,distance);
}
constexpr float Visibility(float normal,bool concealed){return concealed?normal*.20f:normal;}
constexpr bool Still(float speed,float forward,float right){return speed>=0.f&&speed<8.f&&forward>-.05f&&forward<.05f&&right>-.05f&&right<.05f;}
constexpr bool Settled(float elapsed,bool still){return still&&elapsed>=.8f;}
constexpr float BoxVisibility(float normal,bool concealed){return concealed?Visibility(normal,true):(normal<.60f?.60f:normal);}
inline float Settle(float previous,float dt,bool stationary){
    if(!stationary||!std::isfinite(previous)||previous<0.f)return 0.f;
    if(!std::isfinite(dt)||dt<=0.f)return previous;
    const float next=previous+(dt>.1f?.1f:dt);return next>1.f?1.f:next;
}
}
