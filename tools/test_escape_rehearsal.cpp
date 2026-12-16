#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGEscapeRehearsalRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
#include <limits>
int main(){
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
    static_assert(Local(73400,0,289)&&!Local(72999,0,289)&&!Local(73400,0,-11));
}
