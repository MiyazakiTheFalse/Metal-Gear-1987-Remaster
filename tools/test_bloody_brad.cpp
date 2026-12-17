#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBloodyBradRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSpecialistRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace Brad;
    for(unsigned raw=0;raw<32;++raw)for(bool allowed:{false,true}){
        const auto state=Restore(raw,allowed);
        assert(state<=Complete&&Restore(state,allowed)==state);
        if(!allowed||raw>Complete)assert(!state);
        for(unsigned i=0;i<3;++i){
            auto next=Award(state,i);assert(next<=Complete);
            if(i>=2||!Alive(state,i))assert(next==state);
        }
    }
    static_assert(Local(48600,0,289)&&!Local(48199,0,289)&&!Local(48600,0,-11));
    for(int hz:{30,60,120}){
        unsigned state=0;Pair p;assert(p.Begin(state,true));
        int stock=4;
        for(int n=0;n<4;++n){
            const double dt=1./hz;
            auto advance=[&](Phase goal){for(int i=0;i<hz*12&&p.At!=goal;++i)assert(!p.Step(dt,state,true,48600,0,false));assert(p.At==goal);};
            advance(Phase::Signal);assert(!p.Counter(state,p.Target(state),true,true,true));
            advance(Phase::Pressure);
            for(int i=0;i<hz;++i)assert(!p.Step(dt,state,true,Lane[p.Lead].X,Lane[p.Lead].Y,false));
            advance(Phase::Exchange);
            auto i=p.Target(state);assert(p.Counter(state,i,true,true,true));
            assert(!p.Counter(state,i,true,false,true)&&!p.Counter(state,i,true,true,false));
            const auto old=state;const int before=stock;
            assert(Specialist::Spend(stock,true,[&]{return Keycards::Commit(state,Award(state,i),[]{return false;});})==InventoryRules::AwardResult::SaveFailed);
            assert(stock==before&&state==old);
            assert(Specialist::Spend(stock,true,[&]{return Keycards::Commit(state,Award(state,i),[]{return true;});})==InventoryRules::AwardResult::Committed);
            p.Committed(state);assert(!p.Counter(state,i,true,true,true));
            if(n==1){p.Step(dt,state,false,0,0,false);assert(!p.Active&&p.Begin(state,true));}
        }
        assert(Done(state)&&stock==0&&!p.Active&&!p.Begin(state,true));
        for(unsigned s:{2u,6u}){
            Pair survivor;assert(survivor.Begin(s,true));assert(Alive(s,survivor.Lead));
            assert(survivor.Target(s)==survivor.Lead);
        }
    }
}
