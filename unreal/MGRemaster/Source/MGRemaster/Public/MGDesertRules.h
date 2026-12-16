#pragma once
#include <cmath>
namespace Desert {
// Fictional greybox game tiles, not a model of real explosive devices.
struct Point{int X,Y;};
struct Rect{int X,Y,W,D;};
inline constexpr int Start=25800,End=29600,Half=1000;
inline constexpr Rect Floor{27700,0,3800,2000};
inline constexpr Point Lorry{27200,-760};
inline constexpr Point Tiles[]={{26900,-180},{27400,220},{27900,-120},{28500,220}};
inline constexpr unsigned All=(1u<<4)-1;
inline constexpr double Contact=95.,Survey=750.;
constexpr bool InSector(double x,double y,double z){return x>Start&&x<End&&y>-Half&&y<Half&&z>-110&&z<110;}
constexpr double Dist2(double x,double y,Point p){return (x-p.X)*(x-p.X)+(y-p.Y)*(y-p.Y);}
constexpr bool Visible(unsigned i,unsigned spent,bool active,double x,double y,double z){
    return i<4&&active&&!(spent&(1u<<i))&&InSector(x,y,z)&&Dist2(x,y,Tiles[i])<=Survey*Survey;
}
inline bool Crosses(Point p,double x0,double y0,double x1,double y1){
    const double dx=x1-x0,dy=y1-y0,n=dx*dx+dy*dy;
    const double t=n>0?((p.X-x0)*dx+(p.Y-y0)*dy)/n:0.;
    const double a=t<0?0:t>1?1:t;
    return Dist2(x0+a*dx,y0+a*dy,p)<=Contact*Contact;
}
inline unsigned ContactMask(unsigned spent,double x0,double y0,double z0,double x1,double y1,double z1){
    if(!InSector(x0,y0,z0)||!InSector(x1,y1,z1))return 0;
    unsigned hit=0;for(unsigned i=0;i<4;++i)if(!(spent&(1u<<i))&&Crosses(Tiles[i],x0,y0,x1,y1))hit|=1u<<i;
    return hit;
}
constexpr bool SafeVerge(double y){return y<-480||y>480;}
}
