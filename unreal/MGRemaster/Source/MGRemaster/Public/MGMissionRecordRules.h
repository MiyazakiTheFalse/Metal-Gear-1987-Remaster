#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace MissionRecord {
// Counts are events, not unique actors, kills, or a completion score.
enum class Event : unsigned {GuardSight,CameraAlarm,SmallArmsShot,Knockout,GuardDefeat,Report,Count};
constexpr unsigned N=unsigned(Event::Count),MaxCount=999999;
struct State {
    std::array<unsigned,N> Counts{};
    double FieldSeconds=0.;
    bool FromDeployment=false;
    void Record(Event e){
        const auto i=unsigned(e);
        if(i<N&&Counts[i]<MaxCount)++Counts[i];
    }
    unsigned Get(Event e)const{return unsigned(e)<N?Counts[unsigned(e)]:0;}
    void Advance(double dt,bool active){
        if(active&&std::isfinite(dt)&&dt>0.)FieldSeconds=std::min(3599999.,FieldSeconds+dt);
    }
    static State Restore(unsigned version,const std::array<unsigned,N>& values,double seconds,bool fromDeployment){
        State s;
        if(version!=1)return s;
        s.FromDeployment=fromDeployment;
        for(unsigned i=0;i<N;++i){
            s.Counts[i]=std::min(values[i],MaxCount);
            if(values[i]>MaxCount)s.FromDeployment=false;
        }
        if(std::isfinite(seconds)&&seconds>=0.&&seconds<=3599999.)s.FieldSeconds=seconds;
        else s.FromDeployment=false;
        return s;
    }
};
// Per-guard confirmed visual event, once per continuous memory episode.
// Mere suspicion, noise or being struck is not itself a confirmed sighting.
struct SightLatch{
    bool Counted=false;
    bool Observe(bool memory,bool confirmedSight){
        if(!memory){Counted=false;return false;}
        if(!confirmedSight||Counted)return false;
        Counted=true;return true;
    }
};
}
