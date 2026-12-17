#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRescueRankRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace RescueRank;
    static_assert(ClassForCounts(0,0)==1&&ClassForCounts(4,0)==1);
    static_assert(ClassForCounts(5,0)==2&&ClassForCounts(9,0)==2);
    static_assert(ClassForCounts(10,0)==3&&ClassForCounts(14,0)==3);
    static_assert(ClassForCounts(15,0)==4&&ClassForCounts(100,0)==4);
    static_assert(ClassForCounts(15,1)==3&&ClassForCounts(15,4)==1);
    static_assert(LifeAfterRank(41,100,120)==61&&LifeAfterRank(119,120,100)==100);
    static_assert(LifeAfterRank(41,100,100)==41);
    static_assert(SameFloor(90)&&!SameFloor(440)&&!SameFloor(-440));
    static_assert(Outcome(false,false).Handled&&!Outcome(false,false).Committed);
    static_assert(!Outcome(false,true).Handled&&!Outcome(false,true).Committed);
    static_assert(Outcome(true,false).Handled&&Outcome(true,true).Committed);
    for(unsigned before=1;before<=4;++before)for(unsigned after=1;after<=4;++after){
        for(int health=1;health<=int(LifeCap(before));++health){
            const auto projected=Project(before,after,float(health),LifeCap(before));
            assert(projected.Type==(before<after?Change::Promoted:before>after?Change::Demoted:Change::Unchanged));
            assert(projected.MaxLife==LifeCap(after)&&projected.Ammo==AmmoCap(after)&&projected.Rations==RationCap(after));
            assert(projected.Health==LifeAfterRank(float(health),LifeCap(before),LifeCap(after)));
            if(after<=before)assert(projected.Health<=health);
            else assert(projected.MaxLife-projected.Health==LifeCap(before)-health);
        }
    }
    static_assert(AllowedMask(true,true,true,false,false)==(EarlyMask|WorksMask));
    static_assert(AllowedMask(true,true,true,true,false)==(EarlyMask|WorksMask|BasementMask));
    static_assert(AllowedMask(true,true,true,true,true)==BuildingTwoMask);
    static_assert(AllowedMask(false,true,true,true,true)==UpperMask);
    static_assert(AllowedMask(true,false,true,true,true)==OpeningMask);
    static_assert(Summarize(State{EarlyMask,0}).CanPromoteInRegisteredSites);
    static_assert(State{BuildingTwoMask,0}.Class()==3);
    static_assert(AllowedMask(true,true,true,true,true,true,false)==(BuildingTwoMask|SurveyWaterMask));
    static_assert(AllowedMask(true,true,true,true,true,false,true)==BuildingTwoMask);
    static_assert(AllowedMask(true,true,true,true,true,true,true)==KnownMask);
    static_assert(State{KnownMask,0}.Class()==4);
    static_assert(Summarize(State{BuildingTwoMask,0}).ToNext==5&&Summarize(State{BuildingTwoMask,0}).CanPromoteInRegisteredSites);
    static_assert(State{KnownMask^1u,1u}.Class()==2);
    static_assert(!Summarize(State{KnownMask,0}).CanPromoteInRegisteredSites);
    // Every raw 15-bit rescue mask, with both gates and invalid ordering.
    for(unsigned raw=0;raw<=KnownMask;++raw)for(unsigned gate=0;gate<4;++gate){
        const auto allowed=AllowedMask(true,true,true,true,true,gate&1,gate&2);
        const auto state=Restore(raw,KnownMask^raw,allowed);
        assert(state.Valid()&&((state.Rescued|state.Harmed)==allowed));
        assert(!(state.Rescued&~allowed)&&!(state.Harmed&~allowed));
    }
    for(unsigned gates=0;gates<128;++gates){
        const auto allowed=AllowedMask(gates&1,gates&2,gates&4,gates&8,gates&16,gates&32,gates&64);
        auto s=Restore(0,0,allowed);
        for(unsigned id=0;id<SiteCount;++id){
            if(!(allowed&(1u<<id)))continue;
            auto old=s;
            assert(!ResolveDurably(s,id,false,[]{return false;})&&s.Rescued==old.Rescued&&s.Harmed==old.Harmed);
            assert(ResolveDurably(s,id,false,[]{return true;}));
            assert(!ResolveDurably(s,id,false,[]{return true;}));
            assert(HasIntel(s,id));
        }
        assert(Restore(s.Rescued,s.Harmed,allowed).Rescued==s.Rescued);
    }
    for(unsigned raw=0;raw<1024;++raw)for(unsigned gate=0;gate<8;++gate){
        const auto allowed=AllowedMask(true,true,gate&1,gate&2,gate&4);
        auto state=Restore(raw,0,allowed);
        assert(state.Valid()&&!(state.Rescued&~allowed));
        for(unsigned id=5;id<10;++id){
            auto next=state;
            assert(!ResolveDurably(next,id,false,[]{return false;}));
            assert(next.Rescued==state.Rescued&&next.Harmed==state.Harmed);
            assert(ResolveDurably(next,id,false,[]{return true;})==state.Pending(id));
            assert(!ResolveDurably(next,id,false,[]{return true;}));
        }
    }
    for(unsigned r=0;r<64;++r)for(unsigned h=0;h<64;++h)for(unsigned flags=0;flags<4;++flags){
        const unsigned allowed=AllowedMask(flags&1,flags&2);
        auto s=Restore(r,h,allowed);
        assert(s.Valid()&&!(s.Rescued&~allowed)&&!(s.Harmed&~allowed));
        for(unsigned id=0;id<6;++id)for(bool harm:{false,true}){
            auto next=s;unsigned writes=0;
            assert(!ResolveDurably(next,id,harm,[&]{++writes;return false;}));
            assert(next.Rescued==s.Rescued&&next.Harmed==s.Harmed);
            assert(writes==unsigned(s.Pending(id)));
            writes=0;
            assert(ResolveDurably(next,id,harm,[&]{++writes;return true;})==s.Pending(id));
            assert(next.Valid()&&writes==unsigned(s.Pending(id)));
            assert(!ResolveDurably(next,id,harm,[&]{++writes;return true;}));
            assert(writes==unsigned(s.Pending(id)));
        }
    }
}
