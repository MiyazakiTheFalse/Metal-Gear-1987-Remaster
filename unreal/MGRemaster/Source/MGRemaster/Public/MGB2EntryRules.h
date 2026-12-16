#pragma once
#include <cmath>
namespace B2Entry {
inline constexpr int Start=32800,Gate=33400,End=34200;
inline constexpr float CheckSeconds=1.2f,RetrySeconds=2.f;
constexpr bool Level(double z){return z>-110.&&z<110.;}
constexpr bool InArea(double x,double y,double z){return Level(z)&&x>=Start&&x<End&&y>-1000&&y<1000;}
constexpr bool AtCheck(double x,double y,double z){return InArea(x,y,z)&&x>=Gate-190&&x<Gate&&y>-150&&y<150;}
constexpr bool InSightZone(double x,double y,double z){return InArea(x,y,z)&&x<Gate;}
constexpr bool Inside(double x,double y,double z){return InArea(x,y,z)&&x>Gate;}
constexpr bool CloseSafe(double x,double y,double z){return !InArea(x,y,z)||x<Gate-260||x>Gate+260;}
constexpr bool ValidAdmission(bool landed,bool tankWon,bool uniformOwned,bool saved){return landed&&tankWon&&uniformOwned&&saved;}
constexpr bool Eligible(bool landed,bool tankWon,bool compliant,bool still,bool clear,bool local,bool calm){
    return landed&&tankWon&&compliant&&still&&clear&&local&&calm;
}
enum class Event{None,Started,Interrupted,Ready};
struct Check{
    float Left=0.f,Retry=0.f;bool Open=false,Completed=false;
    Event Start(bool eligible){
        if(Open||Completed||Left>0.f||Retry>0.f||!eligible)return Event::None;
        Left=CheckSeconds;return Event::Started;
    }
    Event Step(float dt,bool eligible){
        if(!std::isfinite(dt)||dt<=0.f)return Event::None;
        if(Retry>0.f){Retry-=dt;if(Retry<0.f)Retry=0.f;}
        if(Left<=0.f)return Event::None;
        if(!eligible){Left=0;Retry=RetrySeconds;return Event::Interrupted;}
        Left-=dt;if(Left>0.f)return Event::None;
        Left=0;Completed=true;return Event::Ready;
    }
    void Reset(){Left=Retry=0.f;Open=Completed=false;}
};
template<class Save> bool Admit(bool& admitted,Check& check,Save save){
    if(!check.Completed||check.Open||check.Left>0.f||check.Retry>0.f)return false;
    check.Completed=false;
    if(!admitted){admitted=true;if(!save()){admitted=false;check.Retry=RetrySeconds;return false;}}
    check.Open=true;return true;
}
}
