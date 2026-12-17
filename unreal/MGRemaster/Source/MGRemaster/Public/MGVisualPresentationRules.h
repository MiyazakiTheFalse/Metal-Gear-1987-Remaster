#pragma once
#include <cmath>
#include <algorithm>
// Decorative presentation only. Time and real threat are inputs, never
// mission state, perception, input, camera authority or a save dependency.
namespace VisualPresentation {
inline constexpr double Loop=32.;
struct TitleFrame {float Haze,Drift,Sweep,Glow;};
inline TitleFrame Sample(double seconds,bool reduced){
    if(reduced||!std::isfinite(seconds)||seconds<0.)seconds=0.;
    constexpr double Tau=6.2831853071795864769;
    const double p=std::fmod(seconds,Loop)/Loop*Tau;
    return {float(.5+.5*std::sin(p)),float(.5+.5*std::sin(p+Tau*.25)),
        float(.5+.5*std::sin(p*2.)),float(.5+.5*std::cos(p))};
}
constexpr bool Wide(float width,float height){return width>0.f&&height>0.f&&width/height>=1.45f;}
constexpr float RowY(int row){return .355f+float(row)*.062f;}
constexpr float RowHeight=.055f;
static_assert(RowY(5)+RowHeight<.77f);
// Small, slow, local accent; stable with motion reduction. Never fade
// actual alert text, threat icon or actionable feedback.
inline float ThreatAccent(unsigned threat,double seconds,bool reduced){
    if(!threat)return .55f;
    if(reduced||!std::isfinite(seconds)||seconds<0.)return .9f;
    constexpr double Tau=6.2831853071795864769;
    return float(.80+.10*std::sin(std::fmod(seconds,3.)/3.*Tau));
}
}
