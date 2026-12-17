#pragma once
#include <algorithm>
#include <cmath>
// Temporary game-actor state, not medical simulation. No save schema fields.
namespace Restraint {
constexpr float ContactWindow=1.4f, DownSeconds=24.f, RiseSeconds=1.2f;
enum class Phase {Active,Down,Rising};
enum class Event {None,Knockout,BeginRise,Recovered};
struct State {
    Phase At=Phase::Active;
    float Meter=0.f, Left=0.f, ContactLeft=0.f;
    bool Incapacitated()const{return At!=Phase::Active;}
    Event Hit(float value){
        if(Incapacitated()||!std::isfinite(value)||value<=0.f)return Event::None;
        Meter=std::min(100.f,Meter+value);ContactLeft=ContactWindow;
        if(Meter<100.f)return Event::None;
        At=Phase::Down;Left=DownSeconds;Meter=ContactLeft=0.f;return Event::Knockout;
    }
    Event Step(float dt,bool clear){
        if(!std::isfinite(dt)||dt<=0.f)return Event::None;
        if(At==Phase::Active){
            ContactLeft=std::max(0.f,ContactLeft-dt);
            if(ContactLeft<=0.f)Meter=0.f;
            return Event::None;
        }
        Left=std::max(0.f,Left-dt);
        if(Left>0.f)return Event::None;
        if(At==Phase::Down){
            if(!clear)return Event::None;
            At=Phase::Rising;Left=RiseSeconds;return Event::BeginRise;
        }
        At=Phase::Active;return Event::Recovered;
    }
};
}
