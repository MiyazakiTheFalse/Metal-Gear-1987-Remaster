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
// Sample each square plate into exactly the same art viewport. Overscan
// gives safe parallax without exposing a transparent edge on the far plate.
// The reduced-motion frame has neutral, perfectly aligned crops.
struct TitleCrop {float U,V,W,H;};
inline TitleCrop Crop(float aspect,float drift,float depth,bool reduced){
    if(!std::isfinite(aspect)||aspect<=0.f)aspect=1.f;
    if(!std::isfinite(drift))drift=.5f;
    if(!std::isfinite(depth))depth=0.f;
    const float w=.94f*std::min(1.f,aspect),h=.94f*std::min(1.f,1.f/aspect);
    const float offset=reduced?0.f:(std::clamp(drift,0.f,1.f)-.5f)*std::clamp(depth,-.04f,.04f);
    return {std::clamp((1.f-w)*.5f+offset,0.f,1.f-w),(1.f-h)*.5f,w,h};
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
