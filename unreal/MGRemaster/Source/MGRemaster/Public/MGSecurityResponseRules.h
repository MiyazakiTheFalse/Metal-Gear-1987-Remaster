#pragma once
#include <cmath>
namespace SecurityResponse {
// Layer separation is a conservative prototype rule for stacked ordinary rooms.
constexpr bool SameFloor(double dz){return dz>-110.&&dz<110.;}
constexpr bool CanDistract(bool sameFloor,bool down,bool combatMemory,unsigned awareness){
    return sameFloor&&!down&&!combatMemory&&awareness<2;
}
enum class KnockAction{Ignore,Begin,Redirect,Renew};
constexpr KnockAction ChooseKnock(bool eligible,bool active,bool sameSource,bool searching,bool returning,unsigned renewals){
    if(!eligible)return KnockAction::Ignore;
    if(!active)return KnockAction::Begin;
    if(returning||renewals>=3)return KnockAction::Ignore;
    if(sameSource)return searching?KnockAction::Renew:KnockAction::Ignore;
    return KnockAction::Redirect;
}
constexpr float RenewSearch(float left){return left+.75f<4.5f?left+.75f:4.5f;}
constexpr bool BodyVisible(bool down,bool sameLevel,bool clear,double distance,double facing){
    return down&&sameLevel&&clear&&distance<=650.&&(distance<100.||facing>=.57);
}
constexpr bool Wake(bool credibleSound,bool contact,bool message){
    return credibleSound||contact||message;
}
enum class Event{None,Start,Cancel,Sent};
struct Report {
    float Left=0.f,Cooldown=0.f;
    bool SentForContact=false;
    Event Step(float dt,bool confirmed,bool interrupted){
        if(!std::isfinite(dt)||dt<=0.f)return Event::None;
        if(Cooldown>0.f)Cooldown-=dt;
        if(!confirmed||interrupted){
            const bool was=Left>0.f;Left=0.f;
            if(!confirmed)SentForContact=false;
            if(was)Cooldown=1.f;
            return was?Event::Cancel:Event::None;
        }
        if(SentForContact||Cooldown>0.f)return Event::None;
        if(Left<=0.f){Left=1.25f;return Event::Start;}
        Left-=dt;
        if(Left>0.f)return Event::None;
        Left=0.f;Cooldown=5.f;SentForContact=true;return Event::Sent;
    }
};
}
