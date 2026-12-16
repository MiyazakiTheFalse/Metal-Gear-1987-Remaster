#pragma once
#include <algorithm>
#include <cmath>
namespace DogRules {
constexpr bool Inside(double x,double y,double z){return x>10220&&x<11380&&y>40&&y<1230&&z>-110&&z<95;}
constexpr bool Evidence(bool inside,bool sameLevel,bool clear,double distance,double noise,bool moving){
    return inside&&sameLevel&&clear&&(distance<=180.||(moving&&distance<=480.&&noise>=.20));
}
constexpr bool Contact(bool evidence,double distance){return evidence&&distance<=115.;}
enum class Phase{Patrol,Warn,Search,Recover};
struct State {
    Phase Mode=Phase::Patrol;
    float Left=0.f;
    bool Step(float dt,bool evidence,bool contact){
        if(!std::isfinite(dt)||dt<=0.f)return false;
        dt=std::min(dt,.1f);
        if(Mode==Phase::Patrol){if(evidence){Mode=Phase::Warn;Left=.85f;}return false;}
        if(Mode==Phase::Warn){
            if(!evidence){Mode=Phase::Search;Left=2.5f;return false;}
            Left-=dt;if(Left<=0.f){Mode=Phase::Search;Left=2.5f;if(contact){Mode=Phase::Recover;Left=1.8f;return true;}}return false;
        }
        if(Mode==Phase::Search){
            if(evidence){Mode=Phase::Warn;Left=.85f;return false;}
            Left-=dt;if(Left<=0.f)Mode=Phase::Patrol;return false;
        }
        Left-=dt;if(Left<=0.f){Mode=Phase::Patrol;Left=0.f;}return false;
    }
};
inline constexpr float RestSeconds=2.2f;
struct Routine {
    bool East=true;float Left=0.f;
    void Interrupt(){Left=0.f;}
    bool Step(float dt,bool arrived){
        if(Left>0.f){Left=std::max(0.f,Left-dt);return true;}
        if(!arrived)return false;
        if(East){East=false;Left=RestSeconds;return true;}
        East=true;return false;
    }
};
constexpr double ClampX(double x){return std::clamp(x,10290.,11310.);}
constexpr double ClampY(double y){return std::clamp(y,330.,1150.);}
}
