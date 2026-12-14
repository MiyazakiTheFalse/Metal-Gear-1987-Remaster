#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSocialStealthRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace SocialStealth;
    static_assert(InPost(12000,1310,-11)&&!InPost(12000,900,-11)&&!InPost(12000,1310,440));
    for(unsigned n=0;n<32;++n)assert(Relaxed(n&1,n&2,n&4,n&8,n&16)==(n==15));
    for(unsigned n=0;n<64;++n)assert(Eligible(n&1,n&2,n&4,n&8,n&16,n&32)==(n==63));
    static_assert(Recognition(1,true,true,false,250)<1);
    static_assert(Recognition(1,true,true,true,250)==1);
    static_assert(Recognition(1,true,true,false,170)==1);
    static_assert(Recognition(1,false,true,false,250)==1);
    static_assert(Recognition(1,true,false,false,250)==1);
    for(int hz:{30,60,120}){
        Inspection s;const float dt=1.f/hz;
        assert(s.Start(false)==Event::None&&!s.Open);
        assert(s.Start(true)==Event::Started);
        for(int i=0;i<hz/2;++i)assert(s.Step(dt,true)==Event::None);
        assert(s.Step(dt,false)==Event::Cancelled&&!s.Open);
        assert(s.Start(true)==Event::Started);
        int passed=0;for(int i=0;i<hz*2;++i)passed+=s.Step(dt,true)==Event::Accepted;
        assert(passed==1&&s.Open);
        s.Reset();assert(!s.Open&&s.Left==0.f);
    }
}
