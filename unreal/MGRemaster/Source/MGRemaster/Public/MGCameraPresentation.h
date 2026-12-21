#pragma once
#include "MGBasementRules.h"
#include "MGSurveillanceRules.h"

// World signal and radar geometry are views of the same camera. Neither can
// grant sight, acquire a target, release a lock or advance campaign state.
namespace Surveillance {
enum class Signal : unsigned char { Clear, Warning, Lock, Disrupted };
constexpr Signal ReadSignal(bool disabled,unsigned threat){
    return disabled?Signal::Disrupted:threat>=2?Signal::Lock:threat==1?Signal::Warning:Signal::Clear;
}
constexpr int Bars(Signal signal){
    return signal==Signal::Lock?3:signal==Signal::Warning?2:signal==Signal::Clear?1:0;
}
constexpr float WallYaw(const Placement& p){return (p.Y<0?90.f:-90.f)-p.Yaw;}
constexpr float Pitch=-17.f;

// A bounded clock keeps the motor moving through a jam without drift over
// long sessions. Skip inaudible missed turns after a stall, never replay them.
struct PanCycle {
    double Time=0.;
    float Yaw()const{return Sweep(float(Time),0.f);}
    bool Advance(float dt){
        if(!std::isfinite(dt)||dt<=0.f)return false;
        const bool back=Time>=Period*.5;
        Time=std::fmod(Time+dt,double(Period));
        return dt<=.1f&&back!=(Time>=Period*.5);
    }
};

// The inset shows a plan, so only full-height structure clips its
// rays. Low cover and dynamic occlusion still use the actual 3D sight trace.
inline double FieldReach(const Placement& p,double dx,double dy,unsigned progress){
    if(!std::isfinite(dx)||!std::isfinite(dy)||dx*dx+dy*dy<.99)return 0.;
    double reach=Range;
    auto clip=[&](const Annex3::Block& wall){
        if(wall.H<380)return;
        double enter=0.,leave=reach;
        auto slab=[&](double origin,double dir,double centre,double half){
            if(std::abs(dir)<1e-9)return std::abs(origin-centre)<=half;
            const double a=(centre-half-origin)/dir,b=(centre+half-origin)/dir;
            enter=std::max(enter,std::min(a,b));
            leave=std::min(leave,std::max(a,b));
            return enter<=leave;
        };
        if(slab(p.X,dx,wall.X,.5*wall.W)&&slab(p.Y,dy,wall.Y,.5*wall.D))reach=enter;
    };
    for(const auto& wall:Annex3::Blocks)clip(wall);
    if(!BasementReturn::Open(progress)){
        clip({BasementReturn::West,BasementReturn::Boundary,BasementReturn::Width,48,380});
        clip({BasementReturn::East,BasementReturn::Boundary,BasementReturn::Width,48,380});
    }
    return reach;
}
}
