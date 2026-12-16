#pragma once
#include <cmath>
namespace SocialStealth {
constexpr bool InPost(double x,double y,double z){return x>11720&&x<12480&&y>980&&y<2030&&z>-110&&z<110;}
constexpr bool Relaxed(bool uniform,bool owned,bool unarmed,bool ordinary,bool recentCombat){
    return uniform&&owned&&unarmed&&ordinary&&!recentCombat;
}
constexpr float Recognition(float base,bool post,bool compliant,bool memory,double distance){
    return post&&compliant&&!memory&&distance>=180.?base*.12f:base;
}
constexpr bool Eligible(bool compliant,bool stationary,bool clear,bool calm,bool reach,bool guard){
    return compliant&&stationary&&clear&&calm&&reach&&guard;
}
enum class Event {None,Started,Cancelled,Accepted};
struct Inspection {
    float Left=0.f;
    bool Open=false;
    Event Start(bool eligible){
        if(Open||Left>0.f||!eligible)return Event::None;
        Left=1.2f;return Event::Started;
    }
    Event Step(float dt,bool eligible){
        if(Left<=0.f)return Event::None;
        if(!eligible){Left=0.f;return Event::Cancelled;}
        if(!std::isfinite(dt)||dt<=0.f)return Event::None;
        Left-=dt;if(Left>0.f)return Event::None;
        Left=0.f;Open=true;return Event::Accepted;
    }
    void Reset(){Left=0.f;Open=false;}
};
}
