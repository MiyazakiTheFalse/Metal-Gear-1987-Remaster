#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFireInputRules.h"
#include <cassert>
int main(){
    FireInput::State s;
    s.Press(false);assert(!s.Step(1.f,true));
    s.Press(true);assert(!s.Step(.1f,true));assert(s.Step(.15f,true));
    assert(s.Step(10.f,true));assert(!s.Step(0.f,true));
    s.Release();assert(!s.Step(1.f,true));
    s.Press(true);assert(!s.Step(.3f,false));assert(!s.Step(1.f,true));
    // A successful shot owns recovery, not the input edge.
    s.Press(false);assert(s.Ready());s.RecordShot(false);
    for(int i=0;i<100;++i){s.Release();s.Press(false);assert(!s.Ready());}
    assert(!s.Step(.2f,false)&&!s.Ready());
    s.Press(true);assert(!s.Ready());
    assert(!s.Step(.18f,true)&&s.Ready()); // weapon switch cannot reset recovery
    s.Release();s.Press(true);s.RecordShot(true);assert(!s.Ready());
    assert(!s.Step(.1f,true));assert(s.Step(.14f,true)&&s.Ready());
    s.RecordShot(true);assert(!s.Step(0.f,true)&&!s.Ready());
    assert(!s.Step(-1.f,true)&&!s.Ready());
    assert(!s.Step(std::nanf(""),true)&&!s.Ready());
    assert(!s.Step(.3f,false)&&s.Ready()&&!s.Held);
    s.RecordSpecialist();s.Release();s.Press(true);assert(!s.Ready());
    assert(!s.Step(.5f,true)&&!s.Ready());
    s.Release();s.Press(false);assert(!s.Step(.34f,true)&&!s.Ready());
    assert(!s.Step(.02f,true)&&s.Ready());
    s.RecordShot(false);assert(!s.Ready());s.Release();assert(!s.Step(.4f,false)&&s.Ready());
    // No catch-up burst after a hitch, and release/press spam never exceeds cadence.
    for(int hz:{30,60,120}){
        FireInput::State a;a.Press(true);a.RecordShot(true);int rounds=1;
        const float dt=1.f/hz;
        for(int i=0;i<3*hz;++i){
            if(a.Step(dt,true)){++rounds;a.RecordShot(true);}
        }
        assert(rounds>=11&&rounds<=13);
        assert(a.Step(10.f,true));a.RecordShot(true);assert(!a.Step(0.f,true));
    }
}
