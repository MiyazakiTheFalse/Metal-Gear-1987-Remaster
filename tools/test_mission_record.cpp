#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGMissionRecordRules.h"
#include <cassert>
#include <limits>
#include <initializer_list>
int main(){
    using namespace MissionRecord;
    State s;s.FromDeployment=true;
    for(unsigned i=0;i<N;++i){s.Record(Event(i));assert(s.Get(Event(i))==1);}
    s.Record(Event::Count);assert(s.Get(Event::Count)==0);
    s.Counts[0]=MaxCount;s.Record(Event::GuardSight);assert(s.Counts[0]==MaxCount);
    for(int hz:{30,60,120}){
        State t;
        for(int i=0;i<hz*10;++i)t.Advance(1./hz,true);
        t.Advance(100.,false);t.Advance(-1.,true);t.Advance(std::numeric_limits<double>::quiet_NaN(),true);
        assert(std::abs(t.FieldSeconds-10.)<.000001);
    }
    // Every line is reachable exactly once, including empty and shrinking sections.
    for(unsigned intel=0;intel<31;++intel)for(unsigned record=0;record<21;++record){
        unsigned i=0,r=0,page=0,visited=0;
        while((page=JournalNext(page,intel,record))!=0){
            auto slice=JournalSlice(page,intel,record);
            assert(slice.Count<=JournalRows&&slice.Number==page);
            if(slice.Record){assert(slice.Start==r);r+=slice.Count;}
            else{assert(slice.Start==i);i+=slice.Count;}
            ++visited;
        }
        assert(i==intel&&r==record&&visited==JournalTotal(intel,record));
    }
    assert(JournalNext(99,1,4)==0);
    assert(JournalSlice(99,1,4).Record&&JournalSlice(99,1,4).Count==4);
    assert(JournalSlice(0,3,4).Number==0);
    SightLatch latch;
    assert(!latch.Observe(false,false)&&!latch.Observe(true,false));
    assert(latch.Observe(true,true)&&!latch.Observe(true,true));
    assert(!latch.Observe(true,false)&&!latch.Observe(true,true));
    assert(!latch.Observe(false,false)&&latch.Observe(true,true));
    s.Advance(20.,true);
    const State saved=s;
    s.Record(Event::Knockout);s.Advance(15.,true);
    auto retry=State::Restore(1,saved.Counts,saved.FieldSeconds,saved.FromDeployment);
    assert(retry.Get(Event::Knockout)==1&&retry.FieldSeconds==20.&&retry.FromDeployment);
    assert(!State::Restore(0,s.Counts,10.,true).FromDeployment);
    auto invalid=s.Counts;invalid[0]=MaxCount+1;
    assert(!State::Restore(1,invalid,20.,true).FromDeployment);
    assert(!State::Restore(1,s.Counts,-1.,true).FromDeployment);
}
