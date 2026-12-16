#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGHindRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBossRosterRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace HindRules;
    static_assert(InArena(20500,0,-11)&&!InArena(19350,0,-11)&&!InArena(20500,0,440));
    static_assert(Strike(true,true,255,0)&&!Strike(true,true,256,0)&&!Strike(true,false,0,0)&&!Strike(false,true,0,0));
    static_assert(Counter(true,true,true,false)&&!Counter(true,true,true,true)&&!Counter(true,false,true,false));
    for(int hz:{30,60,120}){
        using namespace BossRoster;
        State fight(Id::HindD);Input in;
        in.Engaged=in.Observed=in.SafeRoute=in.ToolReady=in.ExposureClear=true;
        for(unsigned i=0;i<4;++i){
            for(int frame=0;frame<hz*20&&!(fight.Current==Phase::Recover&&!fight.Credited);++frame)fight.Step(1.f/hz,in);
            assert(fight.Current==Phase::Recover&&!fight.Credited);
            assert(!DurableCredit(fight,[&]{return fight.Credit(in,true);},[&](bool won){assert(won==(i==3));return false;}));
            assert(fight.Progress==i&&!fight.Credited);
            assert(DurableCredit(fight,[&]{return fight.Credit(in,true);},[&](bool won){assert(won==(i==3));return true;}));
            assert(fight.Progress==i+1);
            assert(!DurableCredit(fight,[&]{return fight.Credit(in,true);},[](bool){assert(false);return true;}));
        }
        assert(fight.Done());
        State retreat(Id::HindD);retreat.Step(1.f/hz,in);in.Engaged=false;
        retreat.Step(1.f/hz,in);assert(retreat.Current==Phase::Observe);
    }
}
