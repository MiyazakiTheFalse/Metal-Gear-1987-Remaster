#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGHindRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBossRosterRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSpecialistRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace HindRules;
    static_assert(InArena(20500,0,-11)&&!InArena(19350,0,-11)&&!InArena(20500,0,440));
    static_assert(Strike(true,true,255,0)&&!Strike(true,true,256,0)&&!Strike(true,false,0,0)&&!Strike(false,true,0,0));
    static_assert(Counter(true,true,true,false)&&!Counter(true,true,true,true)&&!Counter(true,false,true,false));
    static_assert(Goals==BossRoster::Get(BossRoster::Id::HindD).Goals);
    for(unsigned bits=0;bits<8;++bits)for(unsigned saved=0;saved<8;++saved){
        const auto expected=(bits&3)!=3?0u:(bits&4)?4u:saved<4?saved:0u;
        assert(RestoreCredits(bits&1,bits&2,bits&4,saved)==expected);
    }
    for(unsigned i=0;i<8;++i)for(bool won:{false,true})
        assert(NextCredit(i,won)==(i<4&&won==(i==3)?i+1:i));
    // Simulate the exact nested stock/mission/victory checkpoint transaction.
    for(unsigned i=0;i<Goals;++i)for(bool ok:{false,true}){
        unsigned credits=i;bool victory=false;int stock=4-int(i);
        auto result=Specialist::Spend(stock,true,[&]{
            return Keycards::Commit(credits,NextCredit(credits,i==3),[&]{
                auto save=[&]{assert(credits==i+1&&stock==3-int(i)&&victory==(i==3));return ok;};
                return i==3?Keycards::Commit(victory,true,save):save();
            });
        });
        assert(result==(ok?InventoryRules::AwardResult::Committed:InventoryRules::AwardResult::SaveFailed));
        assert(credits==i+unsigned(ok)&&stock==4-int(i)-int(ok)&&victory==(ok&&i==3));
        assert(RestoreCredits(true,true,victory,credits)==credits);
    }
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
