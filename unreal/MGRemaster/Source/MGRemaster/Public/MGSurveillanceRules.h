#pragma once
#include <algorithm>
#include <cmath>
namespace Surveillance {
struct Placement { const char* Id; int X,Y,Z; float Yaw,Phase; unsigned Needs; };
inline constexpr Placement Cameras[]={
    {"cctv.annex.card",8890,-958,155,135.f,0.f,3u},
    {"cctv.annex.charge",9320,958,155,-135.f,3.0f,7u}
};
constexpr float Period=8.f, Arc=46.f, Range=650.f, HalfCone=21.f;
constexpr float Warn=.28f, Confirm=1.f, JamTime=8.f, PulseTime=5.f;
constexpr double AnnexFloor=-100., FloorTolerance=75., ChaffRange=800.;
// Existing authored annex only; never compare player centre with ceiling-mounted camera.
constexpr bool Local(double x,double y,double feet){
    return x>=8200.&&x<=10200.&&y>=-1200.&&y<=1200.&&
        feet>AnnexFloor-FloorTolerance&&feet<AnnexFloor+FloorTolerance;
}
constexpr bool JamEligible(bool local,bool active,double distance){
    return local&&active&&distance>=0.&&distance<=ChaffRange;
}
// Posture reduces acquisition speed, not visibility to zero. An exposed box
// remains a conspicuous silhouette; plausible settled concealment is separate.
inline float ScanFactor(float visibility,bool exposedBox){
    return exposedBox?1.f:std::isfinite(visibility)?std::clamp(visibility,.65f,1.f):1.f;
}
inline float Sweep(float t,float phase){
    float u=std::fmod(std::max(0.f,t+phase),Period)/Period;
    return Arc*(1.f-4.f*std::abs(u-.5f));
}
struct State{
    float Suspicion=0,Lost=0;
    double Disabled=0;
    bool Watching=false;
    bool Confirmed=false;
    unsigned Threat()const{
        if(Confirmed)return Lost<1.f?3u:Lost<5.f?2u:1u;
        return Suspicion>=Warn?1u:0u;
    }
    bool Jam(float time){
        if(!std::isfinite(time)||time<=0||Disabled>=time)return false;
        Disabled=time;
        Watching=false;
        return true;
    }
    bool Step(float dt,bool visible,bool transmitter=false,float scanFactor=1.f){
        if(!std::isfinite(dt)||dt<=0)return false;
        // Interference follows elapsed game time even across a frame hitch,
        // while a missed frame can never supply a whole second of evidence.
        const bool blocked=Disabled>0.;
        Disabled=std::max(0.,Disabled-dt);
        Watching=visible&&!blocked;
        dt=std::min(dt,.1f);
        Suspicion=std::clamp(Suspicion+dt*(Watching?(transmitter?1.125f:.9f)*ScanFactor(scanFactor,false):-.9f),0.f,1.f);
        const bool raised=!Confirmed&&Suspicion>=Confirm;
        if(raised)Confirmed=true;
        if(Confirmed){
            if(Watching)Lost=0;
            else Lost+=dt;
            if(Lost>=10.f){Confirmed=false;Lost=0;Suspicion=0;}
        }
        return raised;
    }
    bool HoldsAccess()const{return Threat()==3||Threat()==2;}
};
inline bool InView(float dot,float distance,bool clear){
    return clear&&distance>=75.f&&distance<=Range&&dot>=std::cos(HalfCone*.01745329252f);
}
}
