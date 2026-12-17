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
