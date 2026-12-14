#pragma once
// Engine-neutral mirror of rust/src/lib.rs. Keep the ABI and tests in sync.
#include "mg_legacy_core.h"
#include <algorithm>
#include <cmath>
namespace GuardPerception {
inline float Unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
inline float Attenuation(float distance,float range){
    return std::isfinite(range)&&range>0.f&&distance<=range?std::max(0.f,1.f-distance/range):0.f;
}
inline MgGuardResult Step(const MgGuardFrame& f){
    const float dt=std::isfinite(f.delta_seconds)?std::clamp(f.delta_seconds,0.f,.1f):0.f;
    const float x=f.player_pos.x-f.guard_pos.x,y=f.player_pos.y-f.guard_pos.y;
    const float d=std::hypot(x,y),m=std::hypot(f.guard_forward.x,f.guard_forward.y);
    const float dot=d>1.e-5f&&m>1.e-5f?std::clamp((x*f.guard_forward.x+y*f.guard_forward.y)/(d*m),-1.f,1.f):0.f;
    const float half=std::isfinite(f.vision_half_angle_deg)?std::clamp(f.vision_half_angle_deg,1.f,179.f):45.f;
    const float v= f.line_of_sight && dot>=std::cos(half*.0174532925199433f)?Unit(f.visibility)*Attenuation(d,f.vision_range_m):0.f;
    const float s=Unit(f.noise)*Attenuation(d,f.hearing_range_m);
    const bool seen=v>=.025f, heard=s>=.06f;
    const float old=Unit(f.suspicion);
    float next=old;
    if(seen) next=std::min(1.f,old+dt*(v*1.25f+(heard?s*.55f:0.f)));
    else if(heard && old<.58f) next=std::min(.58f,old+dt*s*.55f);
    else if(!heard || old>.58f) next=std::max(heard?.58f:0.f,old-dt*.23f);
    return {next,next>=.99f?3u:next>=.68f?2u:next>=.22f?1u:0u,
        seen?1u:0u,heard?1u:0u,v,s};
}
// A closed solid obstacle blocks normal movement noise; loud stimuli retain a short,
// attenuated reach. The caller must target the obstacle, not the hidden player.
inline float HearingRange(bool occluded,float noise){
    return occluded?(noise>=.8f?4.f:0.f):11.f;
}
inline float HearingNoise(bool occluded,float noise){return occluded?noise*.45f:noise;}
inline bool CanStrike(bool sight,bool facing,float distance){return sight&&facing&&distance<145.f;}
// After confirmed contact, hold alert briefly, search, then patrol on caution.
// Reacquiring a credible sighting during evasion restarts the alert.
inline uint32_t AdvanceAlert(const MgGuardResult& r,float dt,bool& memory,float& lost,float& remaining){
    dt=std::isfinite(dt)?std::max(0.f,dt):0.f;
    if((r.state==3 && r.sees_player) || (memory && lost<6.2f && r.visual_threat>=.12f)){
        memory=true;lost=0.f;remaining=0.f;return 3;
    }
    if(memory){
        lost+=dt;remaining=std::max(0.f,11.2f-lost);
        if(lost<1.2f)return 3;
        if(lost<6.2f)return 2;
        if(lost<11.2f)return std::max(1u,r.state==2?1u:r.state);
        memory=false;remaining=0.f;
    }
    return r.state==2?1u:r.state;
}
}
