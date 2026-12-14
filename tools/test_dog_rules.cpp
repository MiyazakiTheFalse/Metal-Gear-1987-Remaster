#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGDogRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace DogRules;
    static_assert(Inside(10550,700,-11));
    static_assert(!Inside(10550,-100,-11));
    static_assert(!Inside(10550,700,440));
    static_assert(Evidence(true,true,true,170,0,false));
    static_assert(!Evidence(true,true,false,100,1,true));
    static_assert(!Evidence(true,false,true,100,1,true));
    static_assert(!Evidence(false,true,true,100,1,true));
    static_assert(Evidence(true,true,true,450,.3,true));
    static_assert(!Evidence(true,true,true,450,.1,true));
    static_assert(!Evidence(true,true,true,450,.3,false));
    static_assert(ClampY(-100)==330&&ClampX(11400)==11310);
    for(int hz:{30,60,120}){
        State s;const float dt=1.f/hz;
        assert(!s.Step(dt,true,true)&&s.Mode==Phase::Warn);
        for(int i=0;i<hz/2;++i)assert(!s.Step(dt,true,true));
        assert(!s.Step(dt,false,false)&&s.Mode==Phase::Search);
        for(int i=0;i<hz*3;++i)assert(!s.Step(dt,false,false));
        assert(s.Mode==Phase::Patrol);
        int hits=0;for(int i=0;i<hz;++i)hits+=s.Step(dt,true,true)?1:0;
        assert(hits==1&&s.Mode==Phase::Recover);
        for(int i=0;i<hz;++i)assert(!s.Step(dt,true,true));
    }
}
