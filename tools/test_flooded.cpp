#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGFloodedRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGKeycardRules.h"
#include <cassert>
#include <initializer_list>
#include <limits>
int main(){
    using namespace Flooded;
    constexpr unsigned cards=B2Drain::Card|B2Drain::Six;
    for(unsigned s=0;s<16;++s)for(bool allowed:{false,true}){
        auto r=Restore(s,allowed,cards);assert(r<=7&&Restore(r,allowed,cards)==r);
        for(auto b:{Gear,Refuge,Exit}){
            assert(Mark(r,b,allowed,cards,false,true)==r);
            assert(Mark(r,b,allowed,cards,true,false)==r);
            if(!allowed)assert(Mark(r,b,allowed,cards,true,true)==0);
        }
    }
    unsigned s=0;
    assert(!Keycards::Commit(s,Mark(s,Gear,true,cards,true,true),[]{return false;})&&s==0);
    assert(Keycards::Commit(s,Mark(s,Refuge,true,cards,true,true),[]{return true;})&&s==Refuge);
    assert(SafeRestore(s,60400,160,289)&&!SafeRestore(s,63400,160,289));
    assert(!SafeRestore(7,61700,0,289)&&!SafeRestore(7,60400,160,-11));
    for(int hz:{30,60,120}){
        const double dt=1./hz;Breath b;
        for(int i=0;i<hz*10;++i)assert(!b.Step(dt,true,true,false));
        assert(b.Remaining>0.&&b.Remaining<.4);
        auto before=b.Remaining;
        assert(!b.Step(dt,true,true,true)&&b.Remaining<=before);
        b.Step(dt,true,false,true);assert(b.Remaining==1.&&b.Exhausted==0.);
        for(int i=0;i<hz*24;++i)assert(!b.Step(dt,true,true,true));
        assert(b.Remaining>0.);
        b.Reset();
        for(int i=0;i<hz*14;++i)assert(!b.Step(dt,true,true,false));
        assert(b.Remaining<1.e-7);
        int hits=0;for(int i=0;i<hz*3;++i)hits+=b.Step(dt,true,true,false);
        assert(hits==3);
        assert(!b.Step(100.,false,false,false)&&b.Remaining==1.);
        assert(!b.Step(std::numeric_limits<double>::quiet_NaN(),true,true,false)&&b.Remaining==1.);
    }
    static_assert(Wet(59800,0,289)&&!Wet(59800,800,289)&&!Wet(59800,0,-11));
    static_assert(!Wet(60400,0,289)&&!Wet(63400,0,289));
}
