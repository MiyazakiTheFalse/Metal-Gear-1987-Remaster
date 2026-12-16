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
// Bounded journal pages: intelligence first, record second. Zero is closed.
constexpr unsigned JournalRows=5;
constexpr unsigned JournalPages(unsigned rows){return rows?1+(rows-1)/JournalRows:1;}
constexpr unsigned JournalTotal(unsigned intel,unsigned record){return JournalPages(intel)+JournalPages(record);}
constexpr unsigned JournalNext(unsigned current,unsigned intel,unsigned record){
    return current>=JournalTotal(intel,record)?0:current+1;
}
struct JournalPage{bool Record=false;unsigned Start=0,Count=0,Number=0,Total=0;};
inline JournalPage JournalSlice(unsigned current,unsigned intel,unsigned record){
    const unsigned total=JournalTotal(intel,record);
    if(!current)return {};
    const unsigned page=std::min(current,total),ip=JournalPages(intel);
    const bool stats=page>ip;
    const unsigned start=(stats?page-ip-1:page-1)*JournalRows;
    const unsigned rows=stats?record:intel;
    return {stats,start,start<rows?std::min(JournalRows,rows-start):0u,page,total};
}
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
