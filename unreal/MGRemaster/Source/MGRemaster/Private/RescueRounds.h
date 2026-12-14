#pragma once
#include "Tideworks.h"

namespace RescueRounds
{
// Each pause has a facing, so reading a label and turning a corner have
// different silhouettes. The first stop is the spawn and initial facing.
struct Stop { int X,Y,Yaw; float Pause; };
struct Round { const Stop* Stops; int Count; float Speed; };
template<int N> constexpr Round Make(const Stop (&Path)[N],float Speed){return {Path,N,Speed};}

inline constexpr Stop Crossing[]={
    {800,366,90,1.8f},{1260,366,0,.6f},{1260,25,180,1.15f},
    {835,25,-90,.7f},{790,25,180,.45f},{790,366,90,.4f}
};
inline constexpr Stop Manifold[]={
    {3020,-838,0,1.45f},{2740,-838,-90,1.2f},{3020,-838,90,.2f},
    {3020,-242,180,.4f},{2240,-242,180,.95f},{2240,102,0,.75f},
    {2240,-242,0,.1f},{3020,-242,-90,.15f}
};
inline constexpr Stop Pump[]={
    {3000,1000,90,1.5f},{2390,1000,180,.75f},{2390,760,180,.4f},{1950,760,90,1.3f},
    {1950,590,0,.5f},{2390,590,0,.95f},{2390,1000,0,.25f}
};
inline constexpr Stop Quay[]={
    {4990,-425,90,1.7f},{4990,-548,180,1.1f},{4990,-425,90,.3f},
    {4990,170,180,1.2f},{4290,170,0,.8f},{4990,170,-90,.3f}
};
inline constexpr Round Rounds[]={Make(Crossing,86),Make(Manifold,102),Make(Pump,79),Make(Quay,94)};
inline constexpr int Count=sizeof(Rounds)/sizeof(Round);
inline constexpr bool CanReadSeal(unsigned Mission,bool Copied){
    return (Mission&4) && !(Mission&32) && !Copied;
}
inline constexpr bool CanTakeTag(unsigned Mission,unsigned Service){
    return (Mission&16) && !(Mission&32) && !(Service&Tideworks::Tag);
}
}
