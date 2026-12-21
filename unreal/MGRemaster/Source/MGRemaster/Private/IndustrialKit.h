#pragma once
#include "Foundry.h"
#include <type_traits>

namespace Industrial {
enum Kind { Fold, Baffle, Case, Tray, Count };
struct Spec {
    Foundry::Finish Tint;
    double W,D,H;
};
inline constexpr Spec Models[Count]={
    {Foundry::Iron,53,400,24},
    {Foundry::Iron,220,220,200},
    {Foundry::Umber,300,220,180},
    {Foundry::Iron,160,8,28}
};
struct Body {
    Kind Role;
    double X,Y,Z,W,D,H;

    // Only a shutter changes long axis. In the cross orientation, rotate
    // after local scale. The assembly's parent scale is cancelled by FBatch.
    struct Placement { double XScale,YScale,ZScale,Yaw; };
    Placement Fit() const {
        const Spec& m=Models[Role];
        const bool cross=Role==Fold&&W>D;
        return {(cross?D:W)/m.W,(cross?W:D)/m.D,H/m.H,cross?90.:0.};
    }
    template<class B> void Fallback(B& box) const {
        box(Models[Role].Tint,X,Y,Z,W,D,H);
    }
};

// Non-engine previews and the missing-package path retain the exact box.
template<class B> void Emit(B& box,Kind role,double x,double y,double z,double w,double d,double h){
    const Body body{role,x,y,z,w,d,h};
    if constexpr(std::is_invocable_v<B&,const Body&>)box(body);
    else body.Fallback(box);
}
}
