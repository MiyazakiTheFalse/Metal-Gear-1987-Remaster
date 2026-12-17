#pragma once
#include <algorithm>
#include <cmath>
// Abstract game perception values; not physical acoustic measurements.
namespace StealthFeedback {
enum class Surface{Concrete,Metal,Wood};
constexpr float SurfaceFactor(Surface s){return s==Surface::Metal?1.45f:s==Surface::Wood?.8f:1.f;}
constexpr float SurfaceMovement(float base,Surface s,bool wet,bool grounded){
    return !grounded?0.f:wet?base:std::clamp(base*SurfaceFactor(s),0.f,1.f);
}
struct Stride {
    float Travel=0.f;
    bool Step(float dt,float speed,bool grounded,bool wet,bool active,bool prone){
        if(!grounded||wet||!active||!std::isfinite(speed)||speed<25.f){Travel=0.f;return false;}
        if(!std::isfinite(dt)||dt<=0.f)return false;
        Travel+=std::min(dt,.1f)*std::min(speed,600.f);
        const float length=prone?75.f:105.f;
        if(Travel<length)return false;
        Travel=0.f;return true; // no catch-up or burst after a hitch
    }
};
// A presentation-only score uses the same security read as the radar.
// Never feeds perception, damage, mission flags or inventory.
enum class Accent {None,Caution,Alert,Search,Relief};
struct SecurityRead{
    unsigned Threat=0;float Recovery=0.f,Suspicion=0.f;bool Attack=false;
    void Add(unsigned threat,float recovery,float suspicion){
        threat=std::min(threat,3u);
        if(threat>Threat){Threat=threat;Recovery=0.f;Suspicion=0.f;}
        if(threat==Threat){Recovery=std::max(Recovery,recovery);Suspicion=std::max(Suspicion,suspicion);}
    }
};
struct AudioDecision{bool Stop=false;Accent Play=Accent::None;};
struct Atmosphere{
    unsigned At=0;float Age=0.f,Next=0.f;bool HadAlert=false;
    AudioDecision Step(float dt,unsigned threat,bool enabled){
        if(!enabled){*this=Atmosphere{};return {true,Accent::None};}
        if(!std::isfinite(dt)||dt<=0.f)return {};
        threat=std::min(threat,3u);dt=std::min(dt,.1f);
        const bool changed=threat!=At;
        if(changed){At=threat;Age=0.f;Next=At==3?.45f:At==2?.8f:At==1?1.1f:1.5f;}
        if(At==3)HadAlert=true;
        Age+=dt;
        if(Age+1.e-5f<Next)return {changed,Accent::None};
        if(At==0){
            if(!HadAlert)return {changed,Accent::None};
            HadAlert=false;return {changed,Accent::Relief};
        }
        const auto cue=At==3?Accent::Alert:At==2?Accent::Search:Accent::Caution;
        Next=Age+(At==3?4.5f:At==2?6.f:8.f);
        return {changed,cue};
    }
};
constexpr bool QuietShot(bool handgun,bool equipped){return handgun&&equipped;}
constexpr float Noise(float movement,bool evading,bool loud,bool quiet){
    if(evading||loud)return .95f;
    return quiet&&movement<.25f?.25f:movement;
}
}
