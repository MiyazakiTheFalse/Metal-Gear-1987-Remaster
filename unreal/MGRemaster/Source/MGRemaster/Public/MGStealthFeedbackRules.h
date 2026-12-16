#pragma once
// Abstract game perception values; not physical acoustic measurements.
namespace StealthFeedback {
constexpr bool QuietShot(bool handgun,bool equipped){return handgun&&equipped;}
constexpr float Noise(float movement,bool evading,bool loud,bool quiet){
    if(evading||loud)return .95f;
    return quiet&&movement<.25f?.25f:movement;
}
}
