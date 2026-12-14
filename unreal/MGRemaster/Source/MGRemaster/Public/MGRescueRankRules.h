#pragma once
#include <algorithm>
namespace RescueRank {
// Original five-rescue class cadence; health/capacity are provisional remake
// tuning. Prototype rank-one caps preserved, not represented as original values.
inline constexpr unsigned OpeningMask=7u, UpperMask=24u, KnownMask=31u;
constexpr unsigned Count(unsigned mask){
    unsigned n=0;for(;mask;mask>>=1)n+=mask&1u;return n;
}
struct State {
    unsigned Rescued=0,Harmed=0;
    constexpr bool Valid()const{return !((Rescued|Harmed)&~KnownMask)&&!(Rescued&Harmed);}
    constexpr bool Pending(unsigned id)const{return id<5&&!((Rescued|Harmed)&(1u<<id));}
    constexpr bool Resolve(unsigned id,bool harm){
        if(!Valid()||!Pending(id))return false;
        if(harm)Harmed|=1u<<id;else Rescued|=1u<<id;
        return true;
    }
    constexpr unsigned Class()const{
        // General cadence; current first act offers five eligible prisoners.
        return unsigned(std::clamp(1+int(Count(Rescued)/5)-int(Count(Harmed)),1,4));
    }
};
constexpr int AmmoCap(unsigned rank){return 8+4*(int(std::clamp(rank,1u,4u))-1);}
constexpr int RationCap(unsigned rank){return int(std::clamp(rank,1u,4u));}
constexpr float LifeCap(unsigned rank){return 100.f+20.f*(std::clamp(rank,1u,4u)-1);}
struct Point {unsigned Id;int X,Y;const char* Intel;};
inline constexpr Point Sites[]={
    {0,-8100,650,"The east door needs both your weapon and Card 1."},
    {1,-6500,-720,"Card 2 is kept in this security wing."},
    {2,-4450,720,"They moved another operative to the secret cells."},
    {3,11850,650,"The north store has optical equipment. Check the power switch."},
    {4,14000,650,"He cannot keep firing while he reloads. The supply station is west."}
};
}
