#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBoxRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace Cardboard;
    static_assert(Zone(-7800,2800,489));
    static_assert(!Zone(-7800,2800,-11));
    static_assert(Zone(8735,525,-45)&&Zone(9185,-525,-45));
    static_assert(Zone(9185,-799,-45)&&Zone(9185,-251,-45));
    static_assert(!Zone(9185,-805,-45)&&!Zone(9185,-250,-45));
    static_assert(!Zone(9185,-525,489)&&!Zone(9185,525,-45));
    static_assert(!Zone(8735,0,-45));
    static_assert(Concealed(true,true,true,true,181));
    static_assert(!Concealed(true,true,true,true,180));
    static_assert(!Concealed(true,true,true,false,300));
    static_assert(!CameraConcealed(true,true,true,true,true,300));
    static_assert(Visibility(1,true)<1&&Visibility(1,false)==1);
    float t=0;for(int i=0;i<60;++i)t=Settle(t,1.f/60,true);
    assert(t>=.8f);assert(Settle(t,.01f,false)==0);
    static_assert(Still(0,0,0)&&!Still(8,0,0)&&!Still(0,.05f,0)&&!Still(0,0,-.05f));
    static_assert(Settled(.8f,true)&&!Settled(1,false)&&!Settled(.79f,true));
    static_assert(BoxVisibility(.36f,false)==.60f&&BoxVisibility(.36f,true)<.36f);
    assert(Settle(0,20,true)==.1f);
    assert(Settle(.5f,std::nanf(""),true)==.5f);
    assert(Settle(std::nanf(""),.1f,true)==0);
    for(int hz:{30,60,120}){
        float settled=0;for(int i=0;i<hz;++i)settled=Settle(settled,1.f/hz,true);
        assert(Settled(settled,true)&&!Settled(settled,Still(0,.1f,0)));
        assert(Settle(settled,.01f,false)==0);
    }
}
