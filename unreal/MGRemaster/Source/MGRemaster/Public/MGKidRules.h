#pragma once
#include <cmath>
namespace KidRules {
// Fictional encounter timing and abstract game-space pressure.
struct Pattern { float Warn,Active,Recover,Move,Dot,Interval,Damage; unsigned Pulses; };
constexpr Pattern For(unsigned progress){
    if(progress==0)return {1.35f,1.15f,2.6f,1.4f,.96f,.32f,9.f,3};
    if(progress<3)return {1.65f,1.40f,2.6f,1.55f,.92f,.40f,7.f,4};
    return {1.80f,1.15f,2.9f,1.65f,.975f,.26f,9.f,3};
}
constexpr bool CanHit(bool engaged,bool clear,bool sameLevel,double distance,double dot,unsigned progress){
    return engaged&&clear&&sameLevel&&distance<1900.&&dot>For(progress).Dot;
}
constexpr bool MeleeContact(bool clear,bool sameLevel,double distance,double dot){
    return clear&&sameLevel&&distance>=20.&&distance<165.&&dot>=.58;
}
struct Burst {
    unsigned Count=0;
    float Left=0.f;
    void Reset(){Count=0;Left=0.f;}
    bool Step(float dt,Pattern pattern){
        if(!std::isfinite(dt)||dt<=0.f||Count>=pattern.Pulses)return false;
        Left-=dt;if(Left>0.f)return false;
        ++Count;Left=pattern.Interval;return true; // no catch-up damage in a long frame
    }
};
}
