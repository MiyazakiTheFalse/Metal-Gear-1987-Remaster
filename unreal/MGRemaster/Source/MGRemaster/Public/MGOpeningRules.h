#pragma once
// Original remake layout, not a verified J2ME room map. All units centimetres.
namespace Opening {
enum Bit : unsigned { Brief=1, Weapon=2, Card1=4, Card2=8, Ration=16, Intel=32, GasMask=64, VentOff=128, GasRation=256, YardLink=512 };
constexpr unsigned Required=Brief|Weapon|Card1|Card2;
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr bool Valid(unsigned s){
    return !(s&~1023u) && (!(s&~1u)||Has(s,Brief)) &&
        (!Has(s,Card2)||(Has(s,Weapon)&&Has(s,Card1))) &&
        (!Has(s,Intel)||(Has(s,Weapon)&&Has(s,Card1))) &&
        (!(s&(GasMask|VentOff|GasRation|YardLink))||(Has(s,Weapon)&&Has(s,Card1)));
}
constexpr bool Gate1(unsigned s){return Valid(s)&&Has(s,Weapon)&&Has(s,Card1);}
constexpr bool Gate2(unsigned s){return Valid(s)&&Has(s,Card2);}
constexpr bool CanCapture(unsigned s){return Valid(s)&&(s&Required)==Required;}
constexpr unsigned Acquire(unsigned s,Bit b){
    if(!Valid(s)||Has(s,b)||(!Has(s,Brief)&&b!=Brief))return s;
    const unsigned next=s|unsigned(b);
    return Valid(next)?next:s;
}
struct Point {int X,Y;};
struct Block {int X,Y,W,D,H;};
inline constexpr Point Start{-9300,0}, Pistol{-8650,-560}, FirstCard{-7800,550},
    Food{-8800,650}, Reserve{-8450,650}, SecondCard{-6080,-590}, Prisoner{-6100,650}, Capture{-4200,0};
inline constexpr int MinX=-9600, MaxX=-3600, Half=2300;
inline constexpr int CentreY=100;
inline constexpr Block Blocks[]={
    {-8250,-1000,2700,40,380},{-6250,-1000,500,40,380},{-4975,-1000,1450,40,380},{-3725,-1000,250,40,380},
    // Return passage, lift, and the two stairs. The two new through routes
    // have their own physical shutters with the same card prerequisites.
    {-9150,1000,900,40,380},{-7650,1000,1300,40,380},{-6300,1000,600,40,380},
    {-5300,1000,600,40,380},{-4100,1000,1000,40,380},
    {-9600,-650,40,700,380},{-9600,650,40,700,380},{-3600,0,40,2000,380},
    // Observation refuge and truck-yard cover, not enclosed dead ends.
    {-9020,-410,160,320,220},{-9020,410,160,320,220},
    {-8150,-100,340,200,220},{-7550,-600,180,220,145},
    {-7200,-600,40,800,380},{-7200,600,40,800,380},
    {-6780,320,260,200,220},{-6400,-300,180,240,145},
    {-5600,0,240,280,220},
    {-5200,-600,40,800,380},{-5200,600,40,800,380},
    {-4700,-400,180,200,145},{-4700,400,180,200,145}
};
inline constexpr Point Guards[]={{-7700,-310},{-6560,650},{-4550,0}};
constexpr Point Anchor(unsigned s){
    return Gate2(s)?Point{-5480,-500}:Gate1(s)?Point{-6950,-540}:Start;
}
}
