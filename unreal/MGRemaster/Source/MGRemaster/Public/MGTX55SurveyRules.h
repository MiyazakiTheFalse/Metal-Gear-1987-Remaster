#pragma once
#include "MGB2DrainageRules.h"
#include <algorithm>
#include <cmath>
namespace TX55 {
using B2Drain::Point;
inline constexpr int Start=68600;
inline constexpr Point Chart{69000,-650}, Anchor{69000,0};
inline constexpr Point Stations[]={{70600,700},{71400,-700},{72200,0}};
enum Bit:unsigned{Brief=1,North=2,South=4,East=8};
enum class Symbol:unsigned{Circle,Triangle,Square};
// Fictional display-matching rehearsal only: not sabotage, damage, or a source sequence.
inline constexpr Symbol Required[]={Symbol::Triangle,Symbol::Square,Symbol::Circle};
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr bool Local(double x,double y,double z){return x>=Start&&x<73000&&B2Drain::Second(x,y,z);}
constexpr unsigned Restore(unsigned s,bool admitted,unsigned works){
    if(!admitted||!B2Drain::Has(works,B2Drain::Card)||!B2Drain::Has(works,B2Drain::Six)||(s&~15u)||!Has(s,Brief))return 0;
    return s;
}
constexpr bool Complete(unsigned s){return s==15;}
constexpr unsigned ReadChart(unsigned s,bool local,bool calm){return local&&calm?s|Brief:s;}
constexpr Symbol Display(unsigned phase,unsigned station){return static_cast<Symbol>((phase%3+station%3)%3);}
constexpr unsigned Record(unsigned s,unsigned station,unsigned phase,bool local,bool calm,bool visible){
    if(!local||!calm||!visible||!Has(s,Brief)||station>=3||phase>=3||(s&~15u)||Display(phase,station)!=Required[station])return s;
    return s|(2u<<station);
}
struct Cycle{
    unsigned Phase=0;
    double Left=3.;
    void Step(double dt,bool local){
        if(!local){*this=Cycle{};return;}
        if(!std::isfinite(dt)||dt<=0.)return;
        Left-=std::min(dt,.1);
        if(Left<=1.e-8){Phase=(Phase+1)%3;Left=3.;}
    }
};
}
