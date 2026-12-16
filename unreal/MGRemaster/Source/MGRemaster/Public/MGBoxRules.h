#pragma once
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
inline float Settle(float previous,float dt,bool stationary){
    if(!stationary)return 0.f;
    const float next=previous+(dt>0.f?dt:0.f);return next>1.f?1.f:next;
}
}
