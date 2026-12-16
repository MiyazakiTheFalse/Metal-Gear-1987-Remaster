#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSecurityResponseRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace SecurityResponse;
    static_assert(BodyVisible(true,true,true,650,.57));
    static_assert(!BodyVisible(true,true,false,200,1));
    static_assert(!BodyVisible(true,false,true,200,1));
    static_assert(!BodyVisible(true,true,true,651,1));
    static_assert(!BodyVisible(false,true,true,20,1));
    static_assert(!BodyVisible(true,true,true,300,0));
    static_assert(BodyVisible(true,true,true,90,0));
    for(unsigned n=0;n<8;++n)assert(Wake(n&1,n&2,n&4)==(n!=0));
    for(int rate:{30,60,120}){
        Report r;float dt=1.f/rate;
        assert(r.Step(dt,true,false)==Event::Start);
        for(int i=0;i<rate/2;++i)assert(r.Step(dt,true,false)==Event::None);
        assert(r.Step(dt,false,false)==Event::Cancel);
        for(int i=0;i<rate*2;++i)r.Step(dt,false,false);
        assert(r.Step(dt,true,false)==Event::Start);
        int sent=0;for(int i=0;i<rate*10;++i)if(r.Step(dt,true,false)==Event::Sent)++sent;
        assert(sent==1);
        r.Step(dt,false,false);assert(r.Step(dt,true,false)==Event::Start);
        assert(r.Step(dt,true,true)==Event::Cancel);
    }
}
