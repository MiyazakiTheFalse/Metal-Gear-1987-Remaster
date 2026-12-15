#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBoxRules.h"
#include <cassert>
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
}
