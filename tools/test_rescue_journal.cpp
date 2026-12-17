#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRescueRankRules.h"
#include <cassert>

int main(){
    using namespace RescueRank;
    static_assert(Summarize(State{}).ToNext==5);
    static_assert(Summarize(State{}).CanPromoteInRegisteredSites);
    static_assert(!Summarize(State{},UpperMask).CanPromoteInRegisteredSites);
    static_assert(Summarize(State{7,0},UpperMask).CanPromoteInRegisteredSites);
    static_assert(!Summarize(State{3,0},UpperMask).CanPromoteInRegisteredSites);
    static_assert(Summarize(State{31,0}).Rank==2);
    static_assert(!Summarize(State{31,0},EarlyMask).CanPromoteInRegisteredSites);
    static_assert(Summarize(State{0,1}).ToNext==10);
    static_assert(!Summarize(State{0,1},EarlyMask).CanPromoteInRegisteredSites);
    static_assert(!Summarize(State{7,0},0).CanPromoteInRegisteredSites);
    static_assert(!HasIntel(State{0,1},0));
    static_assert(!HasIntel(State{31,0},32));
    for(unsigned r=0;r<32;++r)for(unsigned h=0;h<32;++h){
        State s{r,h};
        if(!s.Valid())continue;
        auto p=Summarize(s,EarlyMask);
        assert(p.Rescued==Count(r)&&p.Harmed==Count(h));
        assert(p.Pending==5-p.Rescued-p.Harmed&&p.Rank==s.Class());
        unsigned possible=0;
        for(unsigned n=1;n<=p.Pending;++n)
            if(ClassForCounts(p.Rescued+n,p.Harmed)>p.Rank){possible=n;break;}
        assert(p.CanPromoteInRegisteredSites==(possible!=0));
        if(possible)assert(p.ToNext==possible);
        for(unsigned id=0;id<34;++id)
            assert(HasIntel(s,id)==(id<5&&((r>>id)&1u)!=0));
        for(unsigned id=0;id<5;++id){
            auto staged=s;
            bool ok=ResolveDurably(staged,id,false,[]{return false;});
            assert(!ok&&HasIntel(staged,id)==HasIntel(s,id));
            if(ResolveDurably(staged,id,false,[]{return true;}))
                assert(HasIntel(staged,id));
            auto restored=Restore(staged.Rescued,staged.Harmed,KnownMask);
            assert(HasIntel(restored,id)==HasIntel(staged,id));
        }
    }
}
