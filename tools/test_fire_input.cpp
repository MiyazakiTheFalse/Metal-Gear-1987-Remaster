#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFireInputRules.h"
#include <cassert>
int main(){
    FireInput::State s;
    s.Press(false);assert(!s.Step(1.f,true));
    s.Press(true);assert(!s.Step(.1f,true));assert(s.Step(.15f,true));
    assert(s.Step(10.f,true));assert(!s.Step(0.f,true));
    s.Release();assert(!s.Step(1.f,true));
    s.Press(true);assert(!s.Step(.3f,false));assert(!s.Step(1.f,true));
}
