#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGUtilityRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace Utility;
    assert(BeamLive(0)&&BeamLive(3.49)&&!BeamLive(3.5)&&BeamLive(6));
    assert(Trip(13800,0,-11,13960,0,-11,1,2,true));
    assert(!Trip(13800,0,-11,13960,0,-11,4,5,true));
    assert(Trip(13960,0,-11,13800,0,-11,5.9,6.2,true));
    assert(!Trip(13800,500,-11,13960,500,-11,1,2,true));
    assert(!Trip(13800,0,440,13960,0,440,1,2,true));
    assert(!Trip(13800,0,-11,13960,0,-11,1,2,false));
    static_assert(Floor(13400,0,-11)&&!Floor(13400,500,-11)&&!Floor(13400,0,440));
    static_assert(Passage(13500,-1500,-11)&&!Passage(13500,0,-11));
    for(int hz:{30,60,120}){
        Exposure e;const double dt=1./hz;
        assert(!e.Step(dt,true));
        for(int i=0;i<hz/2;++i)assert(!e.Step(dt,true));
        int hits=0;for(int i=0;i<hz;++i)hits+=e.Step(dt,true)?1:0;
        assert(hits>=1&&hits<=2);
        assert(!e.Step(dt,false)&&!e.Inside);
        assert(!e.Step(dt,true));
        assert(!e.Step(dt,false)&&!e.Inside);
    }
}
