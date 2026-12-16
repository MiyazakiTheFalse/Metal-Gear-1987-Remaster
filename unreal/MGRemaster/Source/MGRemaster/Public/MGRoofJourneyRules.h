#pragma once
namespace RoofJourney {
enum Bit : unsigned {Detector=1,Landed=2,Card4=4,AtCourt=8};
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr unsigned Restore(unsigned raw,bool ready,bool chute){
    if(!ready)return 0;
    unsigned safe=raw&15u;
    if(!chute||!Has(safe,Landed))safe&=unsigned(Detector);
    return safe;
}
constexpr bool Valid(unsigned s,bool ready,bool chute){return s==Restore(s,ready,chute);}
constexpr unsigned Depart(unsigned s,bool ready,bool owned,bool equipped,bool eligible){
    return Valid(s,ready,owned)&&ready&&owned&&equipped&&eligible&&!Has(s,AtCourt)?s|Landed|AtCourt:s;
}
constexpr unsigned Return(unsigned s,bool ready,bool owned,bool eligible){
    return Valid(s,ready,owned)&&eligible&&Has(s,AtCourt)?s&~unsigned(AtCourt):s;
}
constexpr unsigned Collect(unsigned s,Bit item,bool ready,bool owned,bool local){
    if(!Valid(s,ready,owned)||!ready||!local)return s;
    if(item==Detector&&!Has(s,AtCourt))return s|Detector;
    if(item==Card4&&Has(s,AtCourt))return s|Card4;
    return s;
}
struct Point{int X,Y;};
struct Rect{int X,Y,W,D;};
inline constexpr Point DetectorBox{18400,1600},Departure{21350,-700},RoofArrival{18400,700},CourtArrival{23250,0},ReturnPost{23200,-700},CardBox{25400,550};
inline constexpr Rect DetectorFloor{18400,1395,800,810};
inline constexpr Rect CourtFloors[]={{23700,0,1400,2000},{24700,0,600,400},{25400,0,800,1600}};
constexpr bool Level(double z){return z>-110&&z<110;}
constexpr bool InDetector(double x,double y,double z){return Level(z)&&x>18020&&x<18780&&y>1000&&y<1780;}
constexpr bool InCourt(double x,double y,double z){return Level(z)&&x>23000&&x<25800&&y>-1000&&y<1000;}
constexpr bool Contains(Rect r,double x,double y){return x>=r.X-r.W/2.&&x<=r.X+r.W/2.&&y>=r.Y-r.D/2.&&y<=r.Y+r.D/2.;}
constexpr bool CourtFloor(double x,double y){for(auto r:CourtFloors)if(Contains(r,x,y))return true;return false;}
}
