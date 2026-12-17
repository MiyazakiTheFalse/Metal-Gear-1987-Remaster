#pragma once
#include "MGFireSectorRules.h"

// Optional authored game encounter; durable panel credits, not original-edition victory.
namespace FireTrooper {
using FireSector::Phase;
inline constexpr B2Drain::Point Actor{48000,0}, Console{46000,820}, Reserve{45900,380};
inline constexpr unsigned PerSide=2, Goals=2*PerSide;
// Base-three encoding preserves independent side credits; invalid saves grant nothing.
constexpr unsigned Restore(unsigned raw,bool eligible){return eligible&&raw<9u?raw:0u;}
constexpr bool Flank(bool heatNorth,double x,double y,double z){
    return FireSector::InApproach(x,y,z)&&x>=47400&&
        (heatNorth?y<=-620:y>=620);
}
struct State {
    bool Active=false, WindowUsed=false;
    unsigned NorthCredits=0, SouthCredits=0;
    Phase Previous=Phase::Clear;
    unsigned Progress()const{return NorthCredits+SouthCredits;}
    unsigned Encoded()const{return NorthCredits+3u*SouthCredits;}
    void RestoreCredits(unsigned raw,bool eligible){Stop();raw=Restore(raw,eligible);NorthCredits=raw%3u;SouthCredits=raw/3u;}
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
    template<class Save> bool CreditDurably(bool heatNorth,Phase phase,bool local,bool visible,bool flank,bool validContact,Save save){
        const State old=*this;
        if(!Credit(heatNorth,phase,local,visible,flank,validContact))return false;
        if(save(Encoded()))return true;
        *this=old;return false;
    }
};
}
