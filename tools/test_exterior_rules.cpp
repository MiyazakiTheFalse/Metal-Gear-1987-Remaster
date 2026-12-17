#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGExteriorRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Private/CoastalLookdev.h"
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
    using namespace CoastalLookdev;
    static_assert(ShadowCount()==2);
    static_assert(Material(Foundry::Water).Roughness<Material(Foundry::Stone).Roughness);
    static_assert(Material(Foundry::Iron).Metallic>Material(Foundry::Stone).Metallic);
    static_assert(Material(Foundry::Lamp).Emission>0.f);
    static_assert(WaterFootprint.X-WaterFootprint.W/2==-11000&&WaterFootprint.X+WaterFootprint.W/2==-9700);
    static_assert(WaterFootprint.Y-WaterFootprint.D/2==-900&&WaterFootprint.Y+WaterFootprint.D/2==100);
    for(int i=0;i<Foundry::Count;++i){
        const auto S=Material(static_cast<Foundry::Finish>(i));
        assert(S.Roughness>=.1f&&S.Roughness<=1.f&&S.Metallic>=0.f&&S.Metallic<=1.f);
        assert(S.Variation>=0.f&&S.Variation<=.2f&&S.Emission>=0.f&&S.Emission<=3.f);
        assert((S.Flow>0.f)==(i==Foundry::Water));
        assert((S.Emission>0.f)==(i==Foundry::Lamp));
    }
    for(const auto L:Lights){
        assert(L.X>=MinX&&L.X<=MaxX&&std::abs(L.Y)<=Half);
        assert(L.Z>0&&L.Lumens>0&&L.Radius>0&&L.SourceRadius>0);
    }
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
