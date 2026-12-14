#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGExteriorRules.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main(){
    using namespace Exterior;
    static_assert(!InWater(StartX,StartY));
    static_assert(!InWater(WadersX,WadersY));
    static_assert(!InWater(ManifestX,ManifestY));
    static_assert(InWater(-10350,-400));
    static_assert(!InWater(-11000,-400)&&!InWater(-9700,-400));
    static_assert(!InWater(-10350,100)&&!InWater(-10350,-900));
    static_assert(Speed(false,false)==1.f&&Speed(false,true)==1.f);
    static_assert(Speed(true,false)==.55f&&Speed(true,true)==.85f);
    unsigned cases=0;
    for(float base:{0.f,.035f,.08f,.10f,.14f,.30f,.95f,1.f})
      for(bool moving:{false,true})for(bool wet:{false,true})for(bool combat:{false,true}){
        float ordinary=Noise(base,moving,wet,false,combat),protectedNoise=Noise(base,moving,wet,true,combat);
        assert(ordinary>=0.f&&ordinary<=1.f&&protectedNoise>=0.f&&protectedNoise<=ordinary);
        if(!moving||!wet||combat)assert(ordinary==base&&protectedNoise==base);
        else assert(std::abs(ordinary-std::min(1.f,base+.28f))<.00001f&&std::abs(protectedNoise-std::min(1.f,base+.03f))<.00001f);
        ++cases;
      }
    std::printf("Exterior water boundaries, speed and %u noise combinations passed\n",cases);
}
