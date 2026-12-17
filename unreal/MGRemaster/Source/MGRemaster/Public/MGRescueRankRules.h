#pragma once
#include <algorithm>
namespace RescueRank {
// Original five-rescue class cadence; health/capacity are provisional remake
// tuning. Prototype rank-one caps preserved, not represented as original values.
inline constexpr unsigned OpeningMask=7u, UpperMask=24u, EarlyMask=31u;
inline constexpr unsigned WorksMask=96u, BasementMask=128u, SecondMask=768u, BuildingTwoMask=1023u;
inline constexpr unsigned SurveyWaterMask=15360u, DevelopmentMask=16384u;
inline constexpr unsigned SiteCount=15, KnownMask=(1u<<SiteCount)-1u, LateMask=KnownMask&~EarlyMask;
constexpr unsigned Count(unsigned mask){
    unsigned n=0;for(;mask;mask>>=1)n+=mask&1u;return n;
}
// Authored optional rescue sites extend the mask without changing the cadence.
constexpr unsigned ClassForCounts(unsigned rescued,unsigned harmed){
    const int promotions=int(std::min(rescued,15u)/5);
    return unsigned(std::clamp(1+promotions-int(std::min(harmed,4u)),1,4));
}
constexpr unsigned AllowedMask(bool openingProvenance,bool upperUnlocked,bool admitted=false,bool five=false,bool six=false,bool seven=false,bool eight=false){
    return (openingProvenance?OpeningMask:0u)|(upperUnlocked?UpperMask:0u)|
        (openingProvenance&&upperUnlocked&&admitted?(WorksMask|(five?BasementMask:0u)|(five&&six?SecondMask:0u)|
         (five&&six&&seven?SurveyWaterMask:0u)|(five&&six&&seven&&eight?DevelopmentMask:0u)):0u);
}
struct State {
    unsigned Rescued=0,Harmed=0;
    constexpr bool Valid()const{return !((Rescued|Harmed)&~KnownMask)&&!(Rescued&Harmed);}
    constexpr bool Pending(unsigned id)const{return id<SiteCount&&!((Rescued|Harmed)&(1u<<id));}
    constexpr bool Resolve(unsigned id,bool harm){
        if(!Valid()||!Pending(id))return false;
        if(harm)Harmed|=1u<<id;else Rescued|=1u<<id;
        return true;
    }
    constexpr unsigned Class()const{
        // General cadence; current authored campaign offers fifteen eligible prisoners.
        return ClassForCounts(Count(Rescued),Count(Harmed));
    }
};
struct Progress {
    unsigned Rescued,Harmed,Pending,Rank,ToNext;
    bool CanPromoteInRegisteredSites;
};
constexpr Progress Summarize(State state,unsigned available=KnownMask){
    const unsigned rescued=Count(state.Rescued&KnownMask);
    const unsigned harmed=Count(state.Harmed&KnownMask);
    const unsigned pending=Count(available&KnownMask&~(state.Rescued|state.Harmed));
    const unsigned rank=ClassForCounts(rescued,harmed);
    unsigned needed=0;
    if(rank<4){
        for(unsigned n=1;n<=15;++n){
            if(ClassForCounts(rescued+n,harmed)>rank){needed=n;break;}
        }
    }
    return {rescued,harmed,pending,rank,needed,needed>0&&needed<=pending};
}
constexpr bool HasIntel(State state,unsigned id){
    return id<32&&((KnownMask&state.Rescued)&(1u<<id))!=0&&!(state.Harmed&(1u<<id));
}
constexpr State Restore(unsigned rescued,unsigned harmed,unsigned allowed){
    const unsigned safe=allowed&KnownMask;
    return {rescued&safe,harmed&safe&~rescued};
}
// Save sees the proposed state, but the actor and inventory are changed only
// after durable success. Failed saves leave the site pending.
template<class Save> bool ResolveDurably(State& state,unsigned id,bool harm,Save save){
    const State old=state;
    if(!state.Resolve(id,harm))return false;
    if(save())return true;
    state=old;return false;
}
constexpr float LifeAfterRank(float life,float previousCap,float nextCap){
    return std::clamp(life+std::max(0.f,nextCap-previousCap),0.f,nextCap);
}
constexpr bool SameFloor(double dz){return dz>-110.&&dz<110.;}
constexpr int AmmoCap(unsigned rank){return 8+4*(int(std::clamp(rank,1u,4u))-1);}
constexpr int RationCap(unsigned rank){return int(std::clamp(rank,1u,4u));}
constexpr float LifeCap(unsigned rank){return 100.f+20.f*(std::clamp(rank,1u,4u)-1);}
// The same projected change drives checkpoint health and the post-commit
// feedback. Capacity is not a stock award; a demotion clamps, not refills.
enum class Change { Unchanged, Promoted, Demoted };
constexpr Change ClassChange(unsigned before,unsigned after){
    return after>before?Change::Promoted:after<before?Change::Demoted:Change::Unchanged;
}
struct Consequence {
    Change Type;
    float Health,MaxLife;
    int Ammo,Rations;
};
constexpr Consequence Project(unsigned before,unsigned after,float life,float previousCap){
    return {ClassChange(before,after),LifeAfterRank(life,previousCap,LifeCap(after)),
        LifeCap(after),AmmoCap(after),RationCap(after)};
}
// A failed interaction is handled by the caller, but must never be reported
// as accepted damage by the actor. These are distinct concepts.
struct Attempt {
    bool Committed=false;
    bool Handled=false;
};
constexpr Attempt Outcome(bool committed,bool harm){
    return {committed,committed||!harm};
}
struct Point {unsigned Id;int X,Y;const char* Intel;int Z=-11;};
inline constexpr Point Sites[]={
    {0,-8100,650,"The east door needs both your weapon and Card 1."},
    {1,-6500,-720,"Card 2 is kept in this security wing."},
    {2,-4450,720,"They moved another operative to the secret cells."},
    {3,11850,650,"The north store has optical equipment. Check the power switch."},
    {4,14000,650,"He cannot keep firing while he reloads. The supply station is west."},
    // Anonymous authored staff, distinct from named story contacts.
    {5,38000,-680,"The roof issue store is reached by the north lift. The south lift returns here.",-11},
    {6,40000,700,"The lower lobby shutter uses Card 5. The roof store is east.",589},
    {7,37000,-680,"The basement records and pump hall have separate passages. Return by the north lift.",-611},
    {8,43300,-680,"The west lift returns to the first floor. Keep it clear.",289},
    {9,45200,-700,"The marked thermal lanes cycle; the dry edges remain clear. Watch before crossing.",289},
    {10,53000,760,"The north ridge and the south service posts both lead east. You can return by either route.",289},
    {11,57500,-760,"The flooded service entrance is ahead. The air kit is in the western equipment recess.",289},
    {12,60480,720,"Rest on dry ground between the inlets. The next flooded section is longer; the edge walkways stay dry.",289},
    {13,64000,-760,"The detention wing is east. There are protected people inside; find a clear view before you fire.",289},
    {14,69500,760,"The development gallery has north and south observation walks. The chart is at the west entrance.",289}
};
}
