#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGRescueRankRules.h"
#include "../unreal/MGRemaster/Source/MGRemaster/Public/MGSurveillanceRules.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
    unsigned states=0;
    for(unsigned r=0;r<32;++r)for(unsigned h=0;h<32;++h){
        RescueRank::State s{r,h};
        if(!s.Valid())continue;
        ++states;
        for(unsigned i=0;i<6;++i)for(bool harm:{false,true}){
            auto next=s;
            const bool expected=s.Pending(i);
            assert(next.Resolve(i,harm)==expected);
            assert(next.Valid());
            assert(!next.Resolve(i,harm));
        }
        assert(s.Class()==(r==31?2u:1u));
    }
    assert(states==243);
    assert(RescueRank::LifeCap(1)==100&&RescueRank::LifeCap(2)==120&&RescueRank::LifeCap(4)==160);
    assert(RescueRank::AmmoCap(1)==8&&RescueRank::AmmoCap(2)==12&&RescueRank::AmmoCap(4)==20);
    assert(RescueRank::RationCap(1)==1&&RescueRank::RationCap(4)==4);
    for(float hz:{30.f,60.f,120.f}){
        const float dt=1.f/hz;
        Surveillance::State normal,tracked,hidden,jammed;
        jammed.Jam(8.f);
        int a=0,b=0;
        for(int i=1;i<=int(hz*2);++i){
            if(normal.Step(dt,true))a=i;
            if(tracked.Step(dt,true,true))b=i;
            hidden.Step(dt,false,true);jammed.Step(dt,true,true);
        }
        assert(a>b&&b>0&&hidden.Threat()==0&&jammed.Threat()==0);
        for(int i=0;i<int(hz*11);++i)tracked.Step(dt,false,true);
        assert(!tracked.HoldsAccess()&&tracked.Threat()==0);
        std::printf("%.0f Hz: normal %.3fs, tracked %.3fs\n",hz,a*dt,b*dt);
    }
    std::printf("%u valid rescue/harm states; all tests passed\n",states);
}
