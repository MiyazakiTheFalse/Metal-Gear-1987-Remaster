#pragma once
#include "MGB2DrainageRules.h"
#include <algorithm>
#include <cmath>
namespace Duck {
using B2Drain::Point;
inline constexpr int Start=64800;
inline constexpr Point Console{65200,-650},Reserve{65200,650},Anchor{65200,0};
inline constexpr Point Hostage[]={{66800,-280},{66800,280}};
inline constexpr Point Target[]={{67200,0},{67200,650},{67200,-650}};
enum Bit:unsigned { Ready=1, Victory=2, RescueA=4, RescueB=8 };
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr bool Local(double x,double y,double z){return x>=Start&&x<68600&&B2Drain::Second(x,y,z);}
constexpr unsigned Restore(unsigned s,bool admitted,unsigned works){
    if(!admitted||!B2Drain::Has(works,B2Drain::Card)||!B2Drain::Has(works,B2Drain::Six)||(s&~15u))return 0;
    if(!Has(s,Ready))return 0;
    if(!Has(s,Victory))return s&unsigned(Ready);
    return s;
}
constexpr unsigned Rescue(unsigned s,unsigned i){return Has(s,Victory)&&i<2?s|unsigned(i==0?RescueA:RescueB):s;}
enum class Phase{Covered,North,South};
enum class Contact{Other,Opponent,Hostage};
enum class Outcome{Ignore,Protected,Credit,Finish,Failed};
// Authored fictional encounter pressure, independent of protected-contact outcomes.
inline constexpr double ExposedSeconds=3.,WarningSeconds=1.25;
inline constexpr float PressureDamage=10.f;
struct Trial{
    bool Active=false,Failed=false,PressureUsed=false;
    unsigned Credits=0,NextSide=1;
    Phase At=Phase::Covered;
    double Left=2.;
    bool Begin(unsigned s,bool local){if(!local||Active||!Has(s,Ready)||Has(s,Victory))return false;*this=Trial{};Active=true;return true;}
    void Step(double dt,bool local){
        if(!local){*this=Trial{};return;}
        if(!Active||!std::isfinite(dt)||dt<=0.)return;
        Left-=std::min(dt,.1);
        if(Left>1.e-8)return;
        if(At==Phase::Covered){At=NextSide==1?Phase::North:Phase::South;Left=ExposedSeconds;PressureUsed=false;NextSide=3-NextSide;}
        else{At=Phase::Covered;Left=2.;}
    }
    bool PressureDue()const{return Active&&At!=Phase::Covered&&!PressureUsed&&Left<=ExposedSeconds-WarningSeconds+1.e-8;}
    // Consume once whether the player is in cover or visible. Never delay a
    // missed pulse until the player emerges; no protected-contact side effect.
    bool ConsumePressure(bool local,bool visible){
        if(!local||!PressureDue())return false;
        PressureUsed=true;return visible;
    }
    unsigned Position()const{return At==Phase::Covered?0:At==Phase::North?1:2;}
    Outcome Hit(Contact c,bool local,bool clear)const{
        if(!Active||!local||!clear||c==Contact::Other)return Outcome::Ignore;
        if(c==Contact::Hostage)return Outcome::Failed;
        if(At==Phase::Covered)return Outcome::Protected;
        return Credits==2?Outcome::Finish:Outcome::Credit;
    }
    void Apply(Outcome result){
        if(result==Outcome::Failed){*this=Trial{};Failed=true;}
        else if(result==Outcome::Credit){++Credits;At=Phase::Covered;Left=2.;}
        else if(result==Outcome::Finish){*this=Trial{};}
    }
};
}
