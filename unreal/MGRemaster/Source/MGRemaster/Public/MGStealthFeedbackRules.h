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
constexpr bool QuietShot(bool handgun,bool equipped){return handgun&&equipped;}
constexpr float Noise(float movement,bool evading,bool loud,bool quiet){
    if(evading||loud)return .95f;
    return quiet&&movement<.25f?.25f:movement;
}
}
