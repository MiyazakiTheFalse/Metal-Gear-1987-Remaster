#pragma once
#include <cmath>
namespace SecurityResponse {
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
