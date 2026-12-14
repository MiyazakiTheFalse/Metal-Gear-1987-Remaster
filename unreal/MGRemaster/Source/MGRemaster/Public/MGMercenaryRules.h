#pragma once
// Remake-authored optional training store; all coordinates are game centimetres.
namespace MercenaryStore {
struct Point {int X,Y;};
inline constexpr int MinX=-5100,MaxX=-3700,North=-1000,South=-2500;
inline constexpr Point Entrance{-4050,-1000}, Reward{-3900,-2350};
inline constexpr Point Posts[]={{-4800,-1650},{-4100,-1670},{-4800,-2180},{-4130,-2200}};
constexpr bool Contains(double x,double y){return x>=MinX&&x<=MaxX&&y>=South&&y<=North;}
constexpr bool Cleared(unsigned spawned,unsigned down){return spawned==15u&&down==15u;}
constexpr bool RewardAvailable(bool cleared,bool owned){return cleared&&!owned;}
constexpr double Clamp(double v,double lo,double hi){return v<lo?lo:v>hi?hi:v;}
constexpr double X(double x){return Clamp(x,MinX+60,MaxX-60);}
constexpr double Y(double y){return Clamp(y,South+60,North-210);}
}
