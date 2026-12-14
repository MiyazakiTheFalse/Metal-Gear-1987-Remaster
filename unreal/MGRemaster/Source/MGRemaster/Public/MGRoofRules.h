#pragma once
#include <cmath>
namespace Roof {
inline constexpr int DeckStart=17800,BridgeStart=19000,BridgeEnd=19700,End=21500;
inline constexpr int ExposedY=0,ShelteredY=650,Width=400;
struct Rect{int X,Y,W,D;};
inline constexpr Rect Floors[]={{18400,0,1200,2000},{19350,0,700,400},{19350,650,700,400},{20600,0,1800,2000}};
inline constexpr Rect Parapets[]={{19000,-600,40,800},{19000,325,40,250},{19000,925,40,150},{21500,0,40,2000}};
constexpr bool Level(double z){return z>-110.&&z<110.;}
constexpr bool Exposed(double x,double y,double z){return Level(z)&&x>BridgeStart&&x<BridgeEnd&&y>-200&&y<200;}
constexpr bool Sheltered(double x,double y,double z){return Level(z)&&x>BridgeStart&&x<BridgeEnd&&y>450&&y<850;}
constexpr bool Exhaust(double x,double y,double z){return Level(z)&&x>17920&&x<18880&&y>-340&&y<340;}
inline bool Gust(double seconds){return std::isfinite(seconds)&&seconds>=0.&&std::fmod(seconds,8.)>=5.;}
constexpr float SpeedLimit(bool exposed,bool gust){return !exposed?10000.f:gust?160.f:280.f;}
constexpr bool Ready(bool defeated,bool parachute){return defeated&&parachute;}
constexpr bool InFloor(Rect r,double x,double y){return x>=r.X-r.W/2.&&x<=r.X+r.W/2.&&y>=r.Y-r.D/2.&&y<=r.Y+r.D/2.;}
constexpr bool Walkable(double x,double y){for(auto r:Floors)if(InFloor(r,x,y))return true;return false;}
}
