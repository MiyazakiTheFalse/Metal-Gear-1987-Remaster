#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRoofJourneyRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
int main(){
    using namespace RoofJourney;
    static_assert(InDetector(DetectorBox.X,DetectorBox.Y,-11)&&!InDetector(DetectorBox.X,DetectorBox.Y,440));
    static_assert(CourtFloor(CourtArrival.X,CourtArrival.Y)&&CourtFloor(CardBox.X,CardBox.Y));
    // Return to sheltered lookout approach, outside the aircraft arena.
    static_assert(RoofArrival.X>19700&&RoofArrival.X<19900&&RoofArrival.Y==650);
    static_assert(!CourtFloor(24700,400));
    for(int x=23250;x<=25400;x+=5)assert(CourtFloor(x,0));
    for(unsigned raw=0;raw<32;++raw)for(unsigned flags=0;flags<16;++flags){
        const bool ready=flags&1,owned=flags&2,equipped=flags&4,eligible=flags&8;
        auto s=Restore(raw,ready,owned);
        assert(Valid(s,ready,owned));
        assert(!Has(s,Card4)||Has(s,Landed));
        assert(!Has(s,AtCourt)||Has(s,Landed));
        const auto d=Depart(s,ready,owned,equipped,eligible);
        assert(Valid(d,ready,owned));
        if(d!=s){assert(ready&&owned&&equipped&&eligible&&!Has(s,AtCourt));assert(Has(d,Landed)&&Has(d,AtCourt));}
        const auto ret=Return(d,ready,owned,eligible);
        assert(Valid(ret,ready,owned));
        if(ret!=d)assert(Has(ret,Landed)&&!Has(ret,AtCourt));
        for(auto item:{Detector,Card4})for(bool local:{false,true}){
            auto next=Collect(s,item,ready,owned,local);
            assert(Valid(next,ready,owned));
            if(next!=s)assert(ready&&local&&(item==Card4?Has(s,AtCourt):!Has(s,AtCourt)));
        }
        unsigned state=s;
        assert(!Keycards::Commit(state,d,[]{return false;}));assert(state==s);
        assert(Keycards::Commit(state,d,[]{return true;})==(s!=d));assert(state==d);
    }
}
