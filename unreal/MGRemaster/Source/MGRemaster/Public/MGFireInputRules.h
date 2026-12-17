#pragma once
#include <algorithm>
#include <cmath>
// Fictional gameplay cadence; seconds are prototype tuning, not weapon specifications.
namespace FireInput {
constexpr float HandgunInterval=.38f, SmgInterval=.24f, SpecialistInterval=.85f;
struct State {
    bool Held=false;
    float Remaining=0.f, ShotRemaining=0.f;
    bool Ready()const{return ShotRemaining<=.00001f;}
    void Press(bool automatic){Held=automatic;Remaining=SmgInterval;}
    // Releasing, re-pressing, holstering and UI transitions cannot erase recovery.
    void Release(){Held=false;}
    void RecordShot(bool automatic){
        ShotRemaining=automatic?SmgInterval:HandgunInterval;
        if(Held)Remaining=SmgInterval;
    }
    // Committed specialist contact shares the same recovery across weapon swaps.
    void RecordSpecialist(){Held=false;ShotRemaining=SpecialistInterval;}
    bool Step(float dt,bool allowed){
        if(!allowed)Release();
        if(!std::isfinite(dt)||dt<=0.f)return false;
        ShotRemaining=std::max(0.f,ShotRemaining-dt);
        if(!Held)return false;
        Remaining=std::max(0.f,Remaining-dt);
        if(Remaining>.00001f||!Ready())return false;
        // At most one input event per frame; no backlog after stalls.
        Remaining=SmgInterval;
        return true;
    }
};
}
