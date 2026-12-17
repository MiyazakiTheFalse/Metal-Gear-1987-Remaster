#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKidRules.h"
#include <cassert>
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBossTactics.h"
#include <initializer_list>
int main(){
    using namespace KidRules;
    static_assert(BossTactics::Remaining(0,4)==4&&BossTactics::Remaining(2,4)==2&&BossTactics::Remaining(5,4)==0);
    static_assert(For(0).Warn<For(1).Warn&&For(1).Warn<For(3).Warn);
    static_assert(For(3).Recover>=For(0).Recover);
    static_assert(For(0).Pulses*For(0).Damage==27);
    static_assert(For(1).Pulses*For(1).Damage==28);
    static_assert(For(3).Pulses*For(3).Damage==27);
    static_assert(!CanHit(true,false,true,100,.99,0));
    static_assert(!CanHit(true,true,false,100,.99,0));
    static_assert(!CanHit(false,true,true,100,.99,0));
    static_assert(!CanHit(true,true,true,1900,.99,0));
    static_assert(CanHit(true,true,true,100,.94,1)&&!CanHit(true,true,true,100,.94,0));
    static_assert(MeleeContact(true,true,100,.6)&&!MeleeContact(false,true,100,.6));
    static_assert(!MeleeContact(true,false,100,.6)&&!MeleeContact(true,true,165,.6));
    for(int hz:{30,60,120})for(unsigned stage:{0u,1u,2u,3u}){
        auto p=For(stage);Burst b;
        unsigned hits=0;
        for(int i=0;i<int(p.Active*hz);++i)hits+=b.Step(1.f/hz,p)?1u:0u;
        assert(hits==p.Pulses);
        assert(!b.Step(10.f,p));b.Reset();
        assert(b.Step(10.f,p)&&b.Count==1);
        assert(!b.Step(.01f,p));
    }
}
