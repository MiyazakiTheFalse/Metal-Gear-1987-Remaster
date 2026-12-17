#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSecurityResponseRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace SecurityResponse;
    static_assert(BodyVisible(true,true,true,650,.57));
    static_assert(PropRadius(true)>PropRadius(false));
    for(unsigned mask=0;mask<8;++mask)
        assert(PropTap(mask&1,mask&2,mask&4,100.,0.)==(mask==5));
    static_assert(!PropTap(true,false,true,166.,0.)&&!PropTap(true,false,true,100.,1.));
    static_assert(!PropTap(true,false,true,-1.,0.)&&PropTap(true,false,true,165.,.1));
    static_assert(SoundReach(850.,850.f,false)&&!SoundReach(851.,850.f,false));
    static_assert(SoundReach(460.,850.f,true)&&!SoundReach(500.,850.f,true));
    // Lower and upper lift layers use their respective capsule-level anchors.
    static_assert(SameFloor((-100+89)-(-11))&&!SameFloor((400+89)-(-11)));
    static_assert(SameFloor((400+89)-489)&&!SameFloor((-100+89)-489));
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
    for(auto evidence:{Evidence::None,Evidence::Sound,Evidence::Radio,Evidence::Body}){
        assert(SoundMayRedirect(evidence,false)==(evidence==Evidence::None||evidence==Evidence::Sound));
        assert(!SoundMayRedirect(evidence,true));
        assert(CanInspectBody(true,false,false,false,false,1,evidence)==(evidence!=Evidence::Body));
        assert(!CanInspectBody(true,true,false,false,false,1,evidence));
        assert(!CanInspectBody(true,false,false,false,true,1,evidence));
        assert(!CanInspectBody(true,false,false,false,false,2,evidence));
    }
    assert(SearchDuration(Evidence::Body)>SearchDuration(Evidence::Sound));
    for(int hz:{30,60,120}){
        TravelClock t;const float dt=1.f/hz;
        // Tiny but real progress remains progress at high refresh rates.
        for(int i=0;i<hz*5;++i)assert(!t.Step(dt,100.,100.-115.*dt*.1,115.f,12.f,1.5f));
        assert(t.Stalled==0.f);
        t.Reset();bool ended=false;
        for(int i=0;i<hz*2;++i)ended|=t.Step(dt,100.,100.,115.f,12.f,1.5f);
        assert(ended);
        t.Reset();ended=false;
        for(int i=0;i<hz*13;++i)ended|=t.Step(dt,100.,99.,115.f,12.f,1.5f);
        assert(ended);
        t.Reset();assert(!t.Step(-1.f,100.,100.,115.f,12.f,1.5f)&&t.Elapsed==0.f);
        for(int i=0;i<hz*8;++i)assert(std::abs(SearchYaw(175.f,i*dt)-175.f)<=32.01f);
    }
    for(unsigned n=0;n<8;++n)assert(Wake(n&1,n&2,n&4)==(n!=0));
    for(auto e:{Evidence::None,Evidence::Sound,Evidence::Radio,Evidence::Body}){
        int rank=ResponseRank(true,true,false,false,1,e,false,false);
        assert(rank==(e==Evidence::None?2:e==Evidence::Sound?1:0));
        assert(!ResponseRank(false,true,false,false,1,e,false,false));
        assert(!ResponseRank(true,false,false,false,1,e,false,false));
        assert(!ResponseRank(true,true,true,false,1,e,false,false));
        assert(!ResponseRank(true,true,false,true,1,e,false,false));
        assert(!ResponseRank(true,true,false,false,2,e,false,false));
        assert(!ResponseRank(true,true,false,false,1,e,false,true));
    }
    static_assert(ResponseRank(true,true,false,false,0,Evidence::None,true,false)==3);
    static_assert(BetterResponder(3,1200.,2,2,300.,1));
    static_assert(!BetterResponder(0,20.,0,0,100.,1));
    static_assert(BetterResponder(2,300.,2,2,400.,1));
    static_assert(BetterResponder(2,300.,1,2,300.,2));
    static_assert(!BetterResponder(2,300.,2,2,300.,1));
    for(int rate:{30,60,120}){
        Report r;float dt=1.f/rate;
        assert(r.Step(dt,true,false,true)==Event::Start);
        for(int i=0;i<rate/2;++i)assert(r.Step(dt,true,false,true)==Event::None);
        assert(r.Step(dt,false,false,true)==Event::Cancel);
        for(int i=0;i<rate*2;++i)r.Step(dt,false,false,true);
        assert(r.Step(dt,true,false,true)==Event::Start);
        int sent=0;for(int i=0;i<rate*10;++i)if(r.Step(dt,true,false,true)==Event::Sent)++sent;
        assert(sent==1);
        // Sight loss and repeated reacquisition in the same episode never dispatch again.
        for(int i=0;i<rate*20;++i)assert(r.Step(dt,i%2==0,false,true)==Event::None);
        assert(r.SentForContact&&r.Left==0.f);
        assert(r.Step(dt,false,false,false)==Event::None&&!r.SentForContact);
        assert(r.Step(dt,true,false,true)==Event::Start);
        assert(r.Step(dt,true,true,true)==Event::Cancel);
        for(int i=0;i<rate*2;++i)r.Step(dt,true,true,true);
        assert(r.Step(dt,true,false,true)==Event::Start);
        assert(r.Step(dt,false,false,false)==Event::Cancel);
        // A dead, recovered or otherwise inactive caller cannot report.
        assert(r.Step(dt,true,false,false)==Event::None);
    }
}
