#pragma once
#include <algorithm>
namespace Exterior {
// All dimensions in cm; water is shallow and on the walkable plane.
struct Block{int X,Y,W,D,H;};
inline constexpr int MinX=-12100,MaxX=-9600,Half=1000;
// Start in the dry concealed approach, west of the first sight screen.
inline constexpr int StartX=-11800,StartY=0;
inline constexpr int WadersX=-11450,WadersY=650;
inline constexpr int ManifestX=-10200,ManifestY=650;
inline constexpr Block Blocks[]={
    {-10850,-1000,2500,40,380},{-10850,1000,2500,40,380},
    {-12100,0,40,2000,380},
    // First truck: rear open on east, cargo enclosure at walking height.
    {-11730,650,40,300,220},{-11450,510,600,30,220},{-11450,790,600,30,220},
    // Second truck: rear open east, side opening south.
    {-10330,650,40,300,220},{-10050,790,600,30,220},
    {-10250,510,200,30,220},{-9850,510,200,30,220},
    // Solid shoreline retaining wall: blocks the initial eastward guard sightline.
    {-11500,0,40,420,240},
    // Shoreline machinery breaks the long north/south sightline.
    {-10900,310,160,180,150},{-10450,-600,180,180,135}
};
constexpr bool InWater(double x,double y){return x>-11000&&x<-9700&&y>-900&&y<100;}
constexpr float Speed(bool wet,bool equipped){return !wet?1.f:equipped?.85f:.55f;}
constexpr float Noise(float base,bool moving,bool wet,bool equipped,bool combat){
    if(!moving||!wet||combat)return base;
    return std::clamp(equipped?base+.03f:base+.28f,0.f,1.f);
}
}
