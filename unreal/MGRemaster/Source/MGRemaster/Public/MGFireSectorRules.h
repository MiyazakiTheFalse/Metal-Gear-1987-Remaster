#pragma once
#include "MGB2DrainageRules.h"
#include <algorithm>
#include <cmath>

// Fictional encounter floor logic, not a physical heat or weapon model.
// No story, enemy or reward is bound by this independently reversible rehearsal.
namespace FireSector {
using B2Drain::Point;
using B2Drain::Rect;
inline constexpr int Start=45800;
inline constexpr Point Vent{46000,-700};
inline constexpr Rect North{46800,400,1000,440}, South{46800,-400,1000,440};
inline constexpr Point EastRefuge{47800,0};
inline constexpr double ClearTime=2.0, WarnTime=2.0, HotTime=2.8, CoolTime=1.4, ContactTime=.75;
inline constexpr float ContactDamage=8.f;
enum class Phase { Clear, Warning, Hot, Cooling };
constexpr Rect Sector(bool north){return north?North:South;}
constexpr bool InRect(Rect r,double x,double y){
    return x>=r.X-r.W*.5&&x<=r.X+r.W*.5&&y>=r.Y-r.D*.5&&y<=r.Y+r.D*.5;
}
constexpr bool InApproach(double x,double y,double z){
    return x>=Start&&x<48200&&B2Drain::Second(x,y,z);
}
constexpr bool InSector(bool north,double x,double y,double z){
    return InApproach(x,y,z)&&InRect(Sector(north),x,y);
}
struct Cycle {
    Phase At=Phase::Clear;
    bool Enabled=false, IsNorth=true, NextNorth=true, Queued=false;
    double Left=ClearTime, Exposure=0.;
    void Reset(){*this=Cycle{};}
    // A switch only changes the next sector. It cannot cancel a warning,
    // prolong a safe phase, turn off the hazard, or repeatedly stack requests.
    bool CanRedirect()const{return Enabled&&!Queued&&(At==Phase::Clear||At==Phase::Cooling);}
    bool Redirect(){
        if(!CanRedirect())return false;
        NextNorth=!NextNorth;Queued=true;return true;
    }
    bool HotAt(double x,double y,double z)const{
        return Enabled&&At==Phase::Hot&&InSector(IsNorth,x,y,z);
    }
    bool Step(double dt,bool local,double x,double y,double z){
        if(!local||!InApproach(x,y,z)){Reset();return false;}
        if(!std::isfinite(dt)||dt<=0.)return false;
        if(!Enabled){Enabled=true;return false;}
        dt=std::min(dt,.1); // Hitches never skip a readable warning.
        Left=std::max(0.,Left-dt);
        if(Left<=1.e-8){
            Exposure=0.;
            switch(At){
            case Phase::Clear:At=Phase::Warning;Left=WarnTime;IsNorth=NextNorth;NextNorth=!IsNorth;Queued=false;break;
            case Phase::Warning:At=Phase::Hot;Left=HotTime;break;
            case Phase::Hot:At=Phase::Cooling;Left=CoolTime;break;
            case Phase::Cooling:At=Phase::Clear;Left=ClearTime;break;
            }
            return false; // No damage on any phase-transition frame.
        }
        if(!HotAt(x,y,z)){Exposure=0.;return false;}
        Exposure+=dt;
        if(Exposure+1.e-8<ContactTime)return false;
        Exposure=0.;return true;
    }
};
}
