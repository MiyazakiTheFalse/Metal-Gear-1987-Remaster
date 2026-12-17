#pragma once
#include "MGB2DrainageRules.h"
#include <algorithm>
#include <cmath>
namespace TX55 {
using B2Drain::Point;
inline constexpr int Start=68600;
inline constexpr Point Chart{69000,-650}, Anchor{69000,0};
inline constexpr Point Stations[]={{70600,700},{71400,-700},{72200,0}};
// Original abstract display sculpture: all parts lie above the existing
// non-walkable centre island. This is an art silhouette, not a functional machine.
inline constexpr B2Drain::Rect Island{71000,0,1400,760};
enum class Finish{Dark,Steel,Panel,Warning};
struct RevealPart{int X,Y,Z,W,D,H;Finish Surface;};
inline constexpr RevealPart RevealParts[]={
    {0,0,120,1320,720,32,Finish::Dark},
    {-400,0,168,100,690,64,Finish::Steel},
    {400,0,168,100,690,64,Finish::Steel},
    {-180,-248,300,900,190,260,Finish::Dark},
    {-180,248,300,900,190,260,Finish::Dark},
    {-360,-248,420,310,180,190,Finish::Steel},
    {-360,248,420,310,180,190,Finish::Steel},
    {180,0,425,860,630,340,Finish::Steel},
    {-170,0,518,260,590,165,Finish::Panel},
    {120,0,650,620,520,160,Finish::Panel},
    {280,0,780,300,340,100,Finish::Dark},
    {170,-322,430,520,12,72,Finish::Panel},
    {170,322,430,520,12,72,Finish::Panel},
    {-565,-248,282,24,190,55,Finish::Warning},
    {-565,248,282,24,190,55,Finish::Warning}
};
constexpr bool InsideIsland(RevealPart p){
    return p.W>0&&p.D>0&&p.H>0&&
        p.X-p.W/2>=-Island.W/2&&p.X+p.W/2<=Island.W/2&&
        p.Y-p.D/2>=-Island.D/2&&p.Y+p.D/2<=Island.D/2&&p.Z-p.H/2>=100;
}
constexpr bool ValidReveal(){for(auto p:RevealParts)if(!InsideIsland(p))return false;return true;}
static_assert(ValidReveal());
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
// Fictional authored mission outcome, not a physical or source-edition sequence.
constexpr bool RestoreDisabled(bool raw,bool campaign,bool brief,unsigned survey){return raw&&campaign&&brief&&Complete(survey);}
constexpr bool CanDisable(bool disabled,bool campaign,bool brief,unsigned survey,bool local,bool calm,bool visible){return !disabled&&RestoreDisabled(true,campaign,brief,survey)&&local&&calm&&visible;}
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
