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
    static_assert(SameFloor(0)&&SameFloor(109)&&SameFloor(-109)&&!SameFloor(110)&&!SameFloor(-300));
    for(unsigned mask=0;mask<8;++mask)for(unsigned awareness=0;awareness<4;++awareness)
        assert(CanDistract(mask&1,mask&2,mask&4,awareness)==(mask==1&&awareness<2));
    for(unsigned repeat=0;repeat<5;++repeat){
        assert(ChooseKnock(false,false,false,false,false,repeat)==KnockAction::Ignore);
        assert(ChooseKnock(true,false,false,false,false,repeat)==KnockAction::Begin);
        assert(ChooseKnock(true,true,true,false,false,repeat)==KnockAction::Ignore);
        assert(ChooseKnock(true,true,false,false,true,repeat)==KnockAction::Ignore);
        assert(ChooseKnock(true,true,true,true,false,repeat)==(repeat<3?KnockAction::Renew:KnockAction::Ignore));
        assert(ChooseKnock(true,true,false,false,false,repeat)==(repeat<3?KnockAction::Redirect:KnockAction::Ignore));
    }
    assert(RenewSearch(1.f)==1.75f&&RenewSearch(4.4f)==4.5f);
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
