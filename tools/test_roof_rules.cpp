#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRoofRules.h"
#include <cassert>
int main(){
    using namespace Roof;
    static_assert(Ready(true,true)&&!Ready(true,false)&&!Ready(false,true));
    static_assert(Exhaust(18400,0,-11)&&!Exhaust(18400,400,-11)&&!Exhaust(18400,0,440));
    static_assert(Exposed(19350,0,-11)&&!Exposed(19350,650,-11)&&!Exposed(19350,0,440));
    static_assert(Sheltered(19350,650,-11)&&!Sheltered(19350,0,-11));
    static_assert(SpeedLimit(false,true)==10000.f&&SpeedLimit(true,true)<SpeedLimit(true,false));
    assert(!Gust(0)&&!Gust(4.99)&&Gust(5)&&Gust(7.99)&&!Gust(8)&&Gust(13));
    // Sample both continuous crossing routes, including their deck seams.
    for(int x=18500;x<=20800;x+=5){assert(Walkable(x,ExposedY));assert(Walkable(x,ShelteredY));}
    assert(!Walkable(19350,325)&&!Walkable(19350,-650));
    for(auto r:Parapets){assert(r.D>0);assert(!(r.X==BridgeStart&&InFloor(r,BridgeStart,ExposedY)));assert(!(r.X==BridgeStart&&InFloor(r,BridgeStart,ShelteredY)));}
}
