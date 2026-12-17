#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGEscapeRehearsalRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
#include <limits>
int main(){
    using namespace EscapeRehearsal;
    for(unsigned s=0;s<16;++s)for(unsigned f=0;f<4;++f)assert(RestoreFinal(s,f&1,f&2)==((f==3&&s<=4)?s:0));
    for(unsigned s=1;s<4;++s){Confrontation fight;assert(fight.Begin(s,true));assert(!fight.CanCredit(s,true,true));
        for(int i=0;i<30;++i)fight.Step(.1,true,false);
        assert(fight.At==FinalPhase::Pressure);assert(fight.Step(.1,true,true));assert(!fight.Step(.1,true,true));
        for(int i=0;i<8;++i)fight.Step(.1,true,false);
        assert(fight.CanCredit(s,true,true)&&!fight.CanCredit(s,false,true)&&!fight.CanCredit(s,true,false));
        fight.CommitCredit(s+1);assert(!fight.CanCredit(s+1,true,true));fight.Step(.1,false,true);assert(!fight.Active);
    }
    static_assert(FinalLocal(74150,0,289)&&!FinalLocal(74150,0,-11)&&!FinalLocal(75200,0,289));
    using namespace EscapeRehearsal;
    constexpr unsigned cards=B2Drain::Card|B2Drain::Six;
    for(unsigned s=0;s<16;++s){auto r=Restore(s,true,cards);assert(Restore(r,true,cards)==r);assert(!Restore(s,false,cards));if(!Has(s,Ready)||s>=4)assert(!r);}
    for(int hz:{30,60,120}){
        Run t;assert(!t.Begin(false,true)&&!t.Begin(true,false)&&t.Begin(true,true));
        assert(!t.Begin(true,true)&&!t.CanFinish(true)&&!t.Mark(2,true)&&!t.Mark(0,false));
        for(int i=0;i<hz*20;++i)t.Step(1./hz,true,true);
        assert(t.Left==Budget&&t.Paused&&!t.ReadResult().Available);t.Step(std::numeric_limits<double>::quiet_NaN(),true,false);assert(t.Left==Budget);
        for(int i=0;i<hz*80;++i)t.Step(1./hz,true,false);
        assert(t.Left>19.9&&t.Left<20.1&&!t.Paused&&t.ReadPressure()==Pressure::Urgent);
        assert(t.Mark(0,true)&&t.CanFinish(true)&&!t.CanFinish(false));
        unsigned saved=Ready;
        assert(!Keycards::Commit(saved,saved|Completed,[]{return false;})&&t.CanFinish(true)&&saved==Ready&&!t.ReadResult().Available);
        assert(Keycards::Commit(saved,saved|Completed,[]{return true;}));assert(t.CommitFinish()&&!t.CanFinish(true));
        const auto result=t.ReadResult();
        assert(result.Available&&result.Routes==1&&result.Elapsed>79.9&&result.Elapsed<80.1);
        assert(std::abs(result.Elapsed+result.Remaining-Budget)<1e-8);
        assert(!t.CommitFinish()&&t.ReadPressure()==Pressure::None);
        t.Step(100.,false,false);assert(t.ReadResult().Remaining==result.Remaining);
        assert(t.Begin(true,true)&&!t.CanFinish(true)&&!t.ReadResult().Available&&t.ReadPressure()==Pressure::Normal);
        assert(t.Mark(1,true));for(int i=0;i<hz*100;++i)t.Step(1./hz,true,false);
        assert(t.At==State::Expired&&!t.CanFinish(true));
        assert(t.Begin(true,true));t.Step(1.,false,false);assert(t.At==State::Abandoned&&!t.CanFinish(true));
        Run loaded;assert(loaded.At==State::Idle&&!loaded.CanFinish(true)&&!loaded.ReadResult().Available&&Restore(saved,true,cards)==saved);
        Run both;assert(both.Begin(true,true));assert(!both.CommitFinish());both.Step(91.,true,false);
        assert(both.ReadPressure()==Pressure::Critical&&both.Mark(0,true)&&both.Mark(1,true)&&both.CommitFinish());
        assert(both.ReadResult().Routes==3&&both.ReadResult().Remaining==9.);
        Run south;assert(south.Begin(true,true)&&south.Mark(1,true)&&south.CommitFinish());assert(south.ReadResult().Routes==2);
        assert(!loaded.CommitFinish()&&!loaded.ReadResult().Available);
    }
    for(unsigned raw=0;raw<400008;++raw)for(unsigned final=0;final<6;++final){
        assert(RestoreClear(raw,false,final)==0);
        assert(RestoreClear(raw,true,final)==(final==4&&(raw&3u)&&(raw>>2)<MaxEscapeMs?raw:0));
    }
    Run actual;assert(!actual.PrepareClear(true,4,true));assert(actual.Begin(true,true));
    actual.Step(12.5,true,false);assert(actual.Mark(1,true));
    assert(!actual.PrepareClear(false,4,true)&&!actual.PrepareClear(true,3,true)&&!actual.PrepareClear(true,4,false));
    const unsigned clear=actual.PrepareClear(true,4,true);assert(clear==((12500u<<2)|2u));
    unsigned durable=0;assert(!Keycards::Commit(durable,clear,[]{return false;})&&!durable&&actual.CanFinish(true));
    assert(Keycards::Commit(durable,clear,[]{return true;}));assert(actual.CommitFinish()&&RestoreClear(durable,true,4)==clear);
    Run expired;assert(expired.Begin(true,true)&&expired.Mark(0,true));expired.Step(Budget,true,false);assert(!expired.PrepareClear(true,4,true));
    static_assert(Local(73400,0,289)&&!Local(72999,0,289)&&!Local(73400,0,-11));
}
