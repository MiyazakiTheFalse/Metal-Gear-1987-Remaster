#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGDesertTwoRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <limits>
#include <initializer_list>
int main(){
    using namespace DesertTwo;
    constexpr unsigned cards=B2Drain::Card|B2Drain::Six;
    for(unsigned raw=0;raw<32;++raw)for(unsigned works=0;works<128;++works)for(bool admitted:{false,true}){
        const auto s=Restore(raw,admitted,works);
        assert(Restore(s,admitted,works)==s);
        if(!admitted||(works&cards)!=cards||raw>=16)assert(!s);
        for(auto b:{Compass,North,South,Arrival}){
            assert(Mark(s,b,false,admitted,works)==s);
            const auto n=Mark(s,b,true,admitted,works);assert((n&s)==s);
            if(!admitted||(works&cards)!=cards)assert(!n);
        }
    }
    unsigned s=0;
    assert(!Keycards::Commit(s,Mark(s,Compass,true,true,cards),[]{return false;})&&s==0);
    assert(Keycards::Commit(s,Mark(s,South,true,true,cards),[]{return true;})&&s==South);
    assert(Keycards::Commit(s,Mark(s,Arrival,true,true,cards),[]{return true;})&&s==(South|Arrival));
    assert(!Has(s,Compass));assert(Mark(s,Arrival,true,true,cards)==s);
    for(int i=0;i<8;++i){assert(Bearing(i*45.)==i);assert(Bearing(i*45.-360.)==i);assert(Bearing(i*45.+720.)==i);}
    assert(Bearing(22.49)==0&&Bearing(22.5)==1&&Bearing(359.)==0);
    assert(Bearing(std::numeric_limits<double>::quiet_NaN())==-1);
    static_assert(Local(52400,0,289)&&!Local(51999,0,289)&&!Local(52400,0,-11));
}
