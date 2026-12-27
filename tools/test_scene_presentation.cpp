#include "MGPresentationRules.h"
#include <cassert>
#include <iostream>

int main()
{
    using namespace MGPresentation;
    unsigned count=0;
    for(int post=-1;post<=4;++post)for(int reflection=-1;reflection<=4;++reflection)
    for(int shadows=-1;shadows<=4;++shadows)for(int effects=-1;effects<=4;++effects)
    for(bool near:{false,true})for(bool open:{false,true})for(bool clarity:{false,true})
    {
        const auto p=Evaluate(post,reflection,shadows,effects,near,open,clarity);
        assert(p.Bloom>=0 && p.Bloom<=.34f);
        assert(p.ReflectionIntensity>=0 && p.ReflectionIntensity<=55.f);
        assert(p.ReflectionMaxRoughness==.60f);
        assert(p.FogDensity>=0 && p.FogDensity<=.007f);
        assert((p.FogDensity>0)==(!clarity && near && open && shadows>=2 && effects>=2));
        if(post<=0) assert(p.Bloom==0);
        if(reflection<=0) assert(p.ReflectionIntensity==0);
        if(clarity)
        {
            const auto quiet=Evaluate(post,reflection,shadows,effects,near,open,false);
            assert(p.Bloom<=quiet.Bloom && p.ReflectionIntensity<=quiet.ReflectionIntensity);
            assert(p.Vignette==0 && p.Saturation==1 && p.Contrast==1);
            assert(p.ShadowWarmth==1 && p.ShadowCoolness==1 && p.FogDensity==0);
        }
        ++count;
    }
    assert(PracticalScattering>0 && PracticalScattering<1);
    assert(PracticalEmission>BloomThreshold && PracticalEmission<=4.f);
    std::cout << count << " presentation policy combinations passed\n";
}
