#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBossRosterRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGBossTactics.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace BossRoster;
void until(State& s, Phase target, Input in, float dt){
    for(int i=0;i<3000&&s.Current!=target;++i)s.Step(dt,in);
    assert(s.Current==target);
}
int main(){
    Input in{true,true,true,true,true,true,true,true,true};
    for(float hz:{30.f,60.f,120.f}){
        const float dt=1/hz;
        for(auto id:{Id::Mercenaries,Id::MachinegunKid,Id::HindD,Id::Tank,Id::Bulldozer,Id::FireTrooper,Id::BloodyBrad,Id::CowardDuck,Id::TX55,Id::BigBoss}){
            State s(id);auto spec=Get(id);
            Input blocked=in;blocked.SafeRoute=false;
            assert(s.Step(dt,blocked).Kind==Action::None);
            assert(s.Current==Phase::Observe);
            if(spec.RequiresTool){blocked=in;blocked.ToolReady=false;assert(!s.CanCommit(blocked));}
            if(id==Id::TX55){
                assert(!s.CanCommit(in));assert(!s.ConfigureSequence(3,false));assert(s.ConfigureSequence(3,true));
                for(unsigned i=0;i<3;++i){
                    while(s.Current==Phase::Recover)s.Step(dt,in);
                    until(s,Phase::Recover,in,dt);assert(!s.Credit(in,true));assert(!s.Sabotage(in,i+1,true));
                    assert(s.Sabotage(in,i,true));assert(!s.Sabotage(in,i,true));
                    if(!s.Done())until(s,Phase::Observe,in,dt);
                }
            }else{
                for(unsigned i=0;i<spec.Goals;++i){
                    while(s.Current==Phase::Recover)s.Step(dt,in);
                    until(s,Phase::Recover,in,dt);
                    assert(!s.Credit(in,false,s.Actor));
                    if(id==Id::CowardDuck){auto bad=in;bad.HostagesSafe=false;assert(!s.Credit(bad,true,s.Actor));}
                    auto good=in;if(id==Id::CowardDuck)good.AllRequiredRescued=false;
                    assert(s.Credit(good,true,s.Actor));assert(!s.Credit(good,true,s.Actor));
                    if(!s.Done())until(s,Phase::Observe,good,dt);
                }
                if(id==Id::CowardDuck){assert(!s.Done());assert(s.Rescue(in));}
            }
            assert(s.Done());
            assert(s.Step(dt,in).Kind==Action::None);
            if(id==Id::BloodyBrad)assert(s.ActorCredits[0]==2&&s.ActorCredits[1]==2);
        }
        State bypass(Id::Mercenaries);assert(!bypass.Bypass(false));assert(bypass.Bypass(true)&&bypass.OptionalBypass);
        State interrupted(Id::MachinegunKid);until(interrupted,Phase::Telegraph,in,dt);
        auto unseen=in;unseen.Observed=false;until(interrupted,Phase::Recover,unseen,dt);
        BossTactics::Policy p;auto a=p.Select(1.15f);assert(a.Style==BossTactics::Attack::Precision);
        p.Record(a.Style,false);p.Record(a.Style,false);a=p.Select(1.15f);assert(a.Style==BossTactics::Attack::Area&&a.Warning>=1.7f);
        p.Record(a.Style,false);assert(p.Select(1.15f).Style==BossTactics::Attack::Precision);
        BossTactics::Memory m;m.Observe();for(int i=0;i<int(hz);++i)m.Lose(dt);assert(m.BeginSearch()&&!m.BeginSearch());
        for(int i=0;i<int(5*hz);++i){m.Lose(dt);}
        assert(!m.Known);
        assert(!BossTactics::CanStrike(false,0,150));assert(!BossTactics::CanStrike(true,151,150));
        std::printf("Roster rules: %.0f Hz passed\n",hz);
    }
}
