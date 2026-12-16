#pragma once
#include "MGAnnexRules.h"
namespace BasementReturn {
inline constexpr int West=8730,East=9750,Width=200,Boundary=-1000;
inline constexpr int MinX=8500,MaxX=10000,OuterY=-1480;
constexpr bool Open(unsigned s){return Annex3::Valid(s)&&Annex3::Has(s,Annex3::Uniform);}
constexpr bool Inside(double x,double y,double z){return x>MinX&&x<MaxX&&y>OuterY&&y<Boundary&&z>-110&&z<110;}
constexpr bool AtPortal(double x){return (x>=West-Width/2&&x<=West+Width/2)||(x>=East-Width/2&&x<=East+Width/2);}
}
