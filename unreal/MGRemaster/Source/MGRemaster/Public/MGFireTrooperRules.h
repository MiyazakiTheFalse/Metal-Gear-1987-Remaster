#pragma once
#include "MGFireSectorRules.h"

// Optional authored game encounter; no original-edition victory or story flag.
namespace FireTrooper {
using FireSector::Phase;
inline constexpr B2Drain::Point Actor{48000,0}, Console{46000,820}, Reserve{45900,380};
inline constexpr unsigned PerSide=2, Goals=2*PerSide;
constexpr bool Flank(bool heatNorth,double x,double y,double z){
    return FireSector::InApproach(x,y,z)&&x>=47400&&
        (heatNorth?y<=-620:y>=620);
}
struct State {
    bool Active=false, WindowUsed=false;
    unsigned NorthCredits=0, SouthCredits=0;
    Phase Previous=Phase::Clear;
    unsigned Progress()const{return NorthCredits+SouthCredits;}
    bool Done()const{return Progress()==Goals;}
    bool Begin(bool local){if(!local||Active||Done())return false;Active=true;WindowUsed=false;Previous=Phase::Clear;return true;}
    void Stop(){Active=false;WindowUsed=false;Previous=Phase::Clear;}
    void Observe(bool local,Phase phase){
        if(!local){Stop();return;}
        if(phase==Phase::Warning&&Previous!=Phase::Warning)WindowUsed=false;
        Previous=phase;
    }
    unsigned SideCredits(bool heatNorth)const{return heatNorth?NorthCredits:SouthCredits;}
    bool Exposed(bool heatNorth,Phase phase)const{
        return Active&&!Done()&&phase==Phase::Cooling&&!WindowUsed&&SideCredits(heatNorth)<PerSide;
    }
    bool Credit(bool heatNorth,Phase phase,bool local,bool visible,bool flank,bool validContact){
        if(!local||!visible||!flank||!validContact||!Exposed(heatNorth,phase))return false;
        if(heatNorth)++NorthCredits;else ++SouthCredits;
        WindowUsed=true;
        if(Done())Active=false;
        return true;
    }
};
}
