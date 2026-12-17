#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFireTrooperRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace FireTrooper;
    static_assert(Flank(true,47600,-800,289)&&Flank(false,47600,800,289));
    static_assert(!Flank(true,47600,800,289)&&!Flank(false,47600,-800,289));
    static_assert(!Flank(true,47600,-800,-11)&&!Flank(true,46800,-800,289));
    for(unsigned bits=0;bits<16;++bits){
        State s;assert(!s.Begin(false)&&s.Begin(true)&&!s.Begin(true));
        assert(!s.Credit(true,Phase::Hot,true,true,true,true));
        assert(s.Credit(true,Phase::Cooling,bits&1,bits&2,bits&4,bits&8)==(bits==15));
        assert(s.Progress()==unsigned(bits==15));
    }
    for(bool first:{false,true}){
        State s;assert(s.Begin(true));
        for(bool side:{first,!first}){
            for(unsigned i=0;i<PerSide;++i){
                s.Observe(true,Phase::Warning);s.Observe(true,Phase::Cooling);
                assert(s.Exposed(side,Phase::Cooling));
                assert(s.Credit(side,Phase::Cooling,true,true,true,true));
                assert(!s.Credit(side,Phase::Cooling,true,true,true,true));
                s.Observe(true,Phase::Clear);
            }
            assert(s.SideCredits(side)==PerSide);
            s.Observe(true,Phase::Warning);
            assert(!s.Exposed(side,Phase::Cooling));
            assert(!s.Credit(side,Phase::Cooling,true,true,true,true));
            if(!s.Done()){const auto n=s.Progress();s.Observe(false,Phase::Hot);
                assert(!s.Active&&s.Progress()==n&&s.Begin(true));}
        }
        assert(s.Done()&&!s.Active&&s.Progress()==Goals&&!s.Begin(true));
    }
    // Durable progress is encoded by independent panels, not transient phase.
    for(unsigned raw=0;raw<16;++raw)for(bool eligible:{false,true}){
        State s;s.RestoreCredits(raw,eligible);
        assert(s.Encoded()==Restore(raw,eligible)&&!s.Active&&!s.WindowUsed);
        if(s.Done())assert(!s.Begin(true));
        else {
            assert(s.Begin(true));s.Observe(true,Phase::Warning);
            for(bool north:{false,true}){
                auto t=s;unsigned writes=0;
                const bool possible=t.Exposed(north,Phase::Cooling);
                assert(!t.CreditDurably(north,Phase::Cooling,true,true,true,true,[&](unsigned){++writes;return false;}));
                assert(t.Encoded()==s.Encoded()&&t.Active==s.Active&&!t.WindowUsed&&writes==unsigned(possible));
                assert(t.CreditDurably(north,Phase::Cooling,true,true,true,true,[&](unsigned next){return next==s.Encoded()+(north?1u:3u);})==possible);
                if(possible){State loaded;loaded.RestoreCredits(t.Encoded(),true);assert(loaded.Encoded()==t.Encoded()&&!loaded.Active);}
            }
        }
    }
    // A new loaded world never confers a story award or restores a hot phase.
    State fresh;assert(!fresh.Active&&!fresh.Done()&&fresh.Progress()==0);
}
