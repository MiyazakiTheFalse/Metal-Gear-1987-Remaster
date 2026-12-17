#pragma once
#include "MGB2DrainageRules.h"
#include <algorithm>
#include <cmath>

namespace Brad {
// Fictional paired encounter. No canonical gate or Card 7 award.
using B2Drain::Point;
using B2Drain::Rect;
inline constexpr int Start=48200;
inline constexpr Point Console{48600,-650}, Reserve{48600,650};
inline constexpr Point Unit[]={{50700,460},{50700,-460}};
inline constexpr Rect Lane[]={{49800,500,1500,440},{49800,-500,1500,440}};
inline constexpr unsigned Goals=2, Complete=8; // base-three: N + 3*S
constexpr bool Local(double x,double y,double z){return x>=Start&&x<52000&&B2Drain::Second(x,y,z);}
constexpr bool Inside(Rect r,double x,double y){return x>=r.X-r.W/2.&&x<=r.X+r.W/2.&&y>=r.Y-r.D/2.&&y<=r.Y+r.D/2.;}
constexpr unsigned Credits(unsigned state,unsigned unit){return unit==0?state%3:state/3;}
constexpr bool Alive(unsigned state,unsigned unit){return unit<2&&Credits(state,unit)<Goals;}
constexpr unsigned Restore(unsigned raw,bool allowed){return allowed&&raw<=Complete?raw:0;}
constexpr unsigned Award(unsigned state,unsigned unit){return state<=Complete&&Alive(state,unit)?state+(unit==0?1:3):state;}
constexpr bool Done(unsigned state){return state==Complete;}
enum class Phase { Observe, Signal, Pressure, Exchange };
struct Pair {
    Phase At=Phase::Observe;
    bool Active=false;
    unsigned Lead=0;
    double Left=1.8,Exposure=0.;
    void Reset(unsigned state){*this=Pair{};Lead=Alive(state,0)?0:1;}
    bool Begin(unsigned state,bool local){if(!local||Active||Done(state))return false;Reset(state);Active=true;return true;}
    unsigned Target(unsigned state)const{return Alive(state,1-Lead)?1-Lead:Lead;}
    bool Counter(unsigned state,unsigned unit,bool local,bool visible,bool clear)const{
        return Active&&local&&visible&&clear&&At==Phase::Exchange&&unit==Target(state)&&Alive(state,unit);
    }
    void Committed(unsigned state){
        if(Done(state)){Reset(state);return;}
        Lead=Alive(state,1-Lead)?1-Lead:Lead;
        At=Phase::Observe;Left=1.8;Exposure=0.;
    }
    bool Step(double dt,unsigned state,bool local,double x,double y,bool visible){
        if(!local||Done(state)){Reset(state);return false;}
        if(!Active||!std::isfinite(dt)||dt<=0.)return false;
        dt=std::min(dt,.1);Left=std::max(0.,Left-dt);
        if(Left<=1.e-8){
            Exposure=0.;
            switch(At){
            case Phase::Observe:At=Phase::Signal;Left=2.0;break;
            case Phase::Signal:At=Phase::Pressure;Left=2.4;break;
            case Phase::Pressure:At=Phase::Exchange;Left=3.0;break;
            case Phase::Exchange:Committed(state);break;
            }
            return false;
        }
        if(At!=Phase::Pressure||!Alive(state,Lead)||!visible||!Inside(Lane[Lead],x,y)){Exposure=0.;return false;}
        Exposure+=dt;if(Exposure+1.e-8<.8)return false;
        Exposure=0.;return true;
    }
};
}
