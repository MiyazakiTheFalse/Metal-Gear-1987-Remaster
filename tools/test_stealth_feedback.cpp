#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGStealthFeedbackRules.h"
#include <cassert>
#include <initializer_list>
#include <limits>
int main(){
    using namespace StealthFeedback;
    static_assert(QuietShot(true,true));
    static_assert(!QuietShot(false,true)&&!QuietShot(true,false));
    static_assert(Noise(0,false,false,true)>0);
    static_assert(Noise(.1f,false,false,true)<Noise(.1f,false,true,false));
    static_assert(Noise(.95f,false,false,true)==.95f);
    static_assert(Noise(0,true,false,true)==.95f);
    static_assert(Noise(0,false,true,true)==.95f);
    static_assert(Noise(.1f,false,false,false)==.1f);
    static_assert(SurfaceMovement(.30f,Surface::Metal,false,true)>SurfaceMovement(.30f,Surface::Concrete,false,true));
    static_assert(SurfaceMovement(.08f,Surface::Metal,false,true)<SurfaceMovement(.30f,Surface::Concrete,false,true));
    static_assert(SurfaceMovement(.95f,Surface::Metal,false,true)==1.f);
    static_assert(SurfaceMovement(.30f,Surface::Wood,false,true)<.30f);
    static_assert(SurfaceMovement(.6f,Surface::Metal,true,true)==.6f);
    static_assert(SurfaceMovement(.6f,Surface::Metal,false,false)==0.f);
    for(int hz:{30,60,120}){
        Stride s;int steps=0;
        for(int i=0;i<10*hz;++i)steps+=s.Step(1.f/hz,210.f,true,false,true,false);
        assert(steps>=18&&steps<=20);
        assert(!s.Step(.1f,210.f,true,true,true,false)&&s.Travel==0.f);
        assert(!s.Step(.1f,210.f,false,false,true,false)&&s.Travel==0.f);
        assert(!s.Step(.1f,210.f,true,false,false,false)&&s.Travel==0.f);
        assert(!s.Step(std::numeric_limits<float>::quiet_NaN(),210.f,true,false,true,false)&&s.Travel==0.f);
        assert(!s.Step(100.f,210.f,true,false,true,false)&&s.Travel<=21.01f);
    }
    // Score follows state, never a repeating per-frame alarm or hidden actor.
    using namespace StealthFeedback;
    SecurityRead read;
    read.Add(1,2.f,.4f);read.Add(3,5.f,.9f);read.Add(2,20.f,1.f);
    assert(read.Threat==3&&read.Recovery==5.f&&read.Suspicion==.9f);
    read.Add(3,6.f,.7f);assert(read.Recovery==6.f&&read.Suspicion==.9f);
    for(int hz:{30,60,120}){
        Atmosphere a;const float dt=1.f/hz;
        for(int i=0;i<hz*3;++i)assert(a.Step(dt,0,true).Play==Accent::None);
        int alerts=0,search=0,relief=0,caution=0;
        for(int i=0;i<hz*10;++i)alerts+=a.Step(dt,3,true).Play==Accent::Alert;
        assert(alerts==3);
        for(int i=0;i<hz*3;++i)search+=a.Step(dt,2,true).Play==Accent::Search;
        assert(search==1);
        for(int i=0;i<hz*2;++i)caution+=a.Step(dt,1,true).Play==Accent::Caution;
        assert(caution==1);
        for(int i=0;i<hz*10;++i)relief+=a.Step(dt,0,true).Play==Accent::Relief;
        assert(relief==1);
        a.Step(dt,3,true);assert(a.Step(dt,3,false).Stop);
        for(int i=0;i<hz*3;++i)assert(a.Step(dt,0,true).Play==Accent::None);
        assert(a.Step(std::numeric_limits<float>::quiet_NaN(),3,true).Play==Accent::None);
    }
}
