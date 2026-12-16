#pragma once
namespace FireInput {
struct State {
    bool Held=false;
    float Remaining=0.f;
    void Press(bool automatic){Held=automatic;Remaining=.24f;}
    void Release(){Held=false;}
    bool Step(float dt,bool allowed){
        if(!allowed){Release();return false;}
        if(!Held)return false;
        Remaining-=dt>0.f?dt:0.f;
        if(Remaining>0.f)return false;
        // At most one input event per frame; no backlog after stalls.
        Remaining=.24f;
        return true;
    }
};
}
