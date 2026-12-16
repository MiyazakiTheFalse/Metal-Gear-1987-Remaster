#pragma once
#include <algorithm>
#include <cmath>
// Provisional connected 3D layout; not asserted as original J2ME coordinates.
namespace UpperWing {
enum Bit : unsigned { Blast=1, Infrared=2, PowerOff=4, KidDefeated=8, Parachute=16, Smg=32 };
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr bool Prepared(unsigned s){return Has(s,Blast)&&Has(s,Infrared);}
constexpr bool Valid(unsigned s){return !(s&~63u)&&(!Has(s,KidDefeated)||Prepared(s))&&(!Has(s,Parachute)||Has(s,KidDefeated))&&(!Has(s,Smg)||Prepared(s));}
constexpr unsigned Next(unsigned s,Bit b){const auto n=s|unsigned(b);return Valid(s)&&Valid(n)?n:s;}
struct Point{int X,Y;};
struct Block{int X,Y,W,D,H;};
inline constexpr Point BlastBox{12150,-700}, IRBox{12200,670}, Switch{12700,670},
    Reserve{14000,-680}, Kid{15900,0}, ChuteBox{17100,620}, SmgBox{14100,710};
inline constexpr int MinX=11400, MaxX=17800;
inline constexpr Block Blocks[]={
    {12150,-1000,1500,40,380},{13500,-1000,600,40,380},{15950,-1000,3700,40,380},{11600,1000,400,40,380},{15000,1000,5600,40,380},
    {11400,500,40,1000,380},{17800,-600,40,800,380},{17800,600,40,800,380},
    {12400,0,220,560,220},{12700,-520,180,220,145},
    {13200,650,200,200,220},{13700,-650,180,200,145},
    {14400,-600,40,800,380},{14400,600,40,800,380},
    {14900,-440,220,250,220},{14900,440,220,250,220},
    {15300,-740,180,200,145},{15300,740,180,200,145},
    {15550,-440,180,180,220},{15550,440,180,180,220},
    {16400,-700,200,180,145},{16400,700,200,180,145},
    {16700,-600,40,800,380},{16700,600,40,800,380}
};
// Roof staging: a low exposed service deck between two permanently safe verges.
// This is remake-authored geometry, not the source game's verified rooftop.
constexpr bool InRoofBlast(double x,double y){return x>17920&&x<18880&&y>-340&&y<340;}
constexpr float RoofExposureDamage(bool suitEquipped){return suitEquipped?0.f:8.f;}
// Source audit places parachute checks at departure, not bridges.
constexpr bool RoofReady(unsigned s){return Valid(s)&&Has(s,KidDefeated);}
constexpr bool DescentPrepared(unsigned s,bool equipped){return RoofReady(s)&&Has(s,Parachute)&&equipped;}
constexpr bool InHazard(double x,double y){return x>13100&&x<13700&&y>-340&&y<340;}
// The beam detects a crossing in either direction, including a long frame.
// Use actual segment intersection, not a per-frame proximity hit.
inline bool CrossesBeam(double x0,double y0,double x1,double y1){
    constexpr double X=13880.;
    if((x0<X)==(x1<X)||x0==x1)return false;
    const double t=(X-x0)/(x1-x0);
    const double y=y0+(y1-y0)*t;
    return y>-340.&&y<340.;
}
constexpr bool Engaged(bool before,double x,double y){return x>(before?14280:14470)&&x<16670&&y>-960&&y<960;}
constexpr int LaneY(unsigned lane){return lane%3==0?0:lane%3==1?-300:300;}
constexpr Point Anchor(unsigned s){
    return Has(s,Parachute)?Point{17000,0}:Has(s,KidDefeated)?Point{16550,0}:Prepared(s)?Point{14000,0}:Point{11650,-500};
}
}
