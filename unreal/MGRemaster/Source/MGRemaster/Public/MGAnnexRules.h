#pragma once
// Comparative MSX2-inspired progression; all spatial dimensions are remake-authored.
#include <algorithm>
#include <cmath>
namespace Annex3 {
enum Bit : unsigned { Gear=1, Defeated=2, Card=4, Charge=8, Breach=16, Uniform=32 };
constexpr bool Valid(unsigned s){return s==0||s==1||s==3||s==7||s==15||s==31||s==63;}
constexpr bool Has(unsigned s,Bit bit){return (s&bit)!=0;}
constexpr bool CarriesCharge(unsigned s){return Valid(s)&&Has(s,Charge)&&!Has(s,Breach);}
constexpr unsigned Next(unsigned s,Bit bit){
    const unsigned next=s|unsigned(bit);
    return Valid(s)&&s==unsigned(bit)-1&&Valid(next)?next:s;
}
struct Point { int X,Y; };
constexpr Point Anchor(unsigned s){
    return Has(s,Breach)?Point{9240,-600}:Has(s,Card)?Point{8770,0}:
        Has(s,Defeated)?Point{8300,650}:Has(s,Gear)?Point{6120,0}:Point{5180,800};
}
struct Block { int X,Y,W,D,H; };
// Centimetres, floor at -100. Cover is deliberate, not random decoration.
inline constexpr Block Blocks[]={
    {7115,-1000,3030,40,380},{9240,-1000,820,40,380},{9925,-1000,150,40,380},{7800,1000,4400,40,380},{10000,-880,40,240,380},{10000,320,40,1360,380},
    {6800,-600,40,800,380},{6800,600,40,800,380},
    {6220,360,300,150,120},{6480,-650,160,250,180},
    {7200,-400,180,240,220},{7200,400,180,240,220},
    {7650,-720,200,180,145},{7650,720,200,180,145},
    {8150,-800,200,180,140},{8150,800,200,180,140},
    {8500,-600,40,800,380},{8500,600,40,800,380},
    {8950,-600,40,800,380},{8950,600,40,800,380},
    {9400,-850,40,300,380},{9400,250,40,1500,380}
};
inline constexpr Point Entry{5600,0}, Armoury{6100,-560}, Boss{8000,0}, CardBox{8750,-560},
    ChargeBox{9160,650}, WeakPanel{9400,-600}, UniformBox{9750,-560};
// New provisional landing, attached to the existing east wall without changing the arena.
inline constexpr Point LandingGate{10000,-560}, LandingReserve{10900,-720}, LandingBrief{11200,-420};
inline constexpr Block LandingBlocks[]={
    {10700,-1000,1400,40,380},{10200,0,400,40,380},{11050,0,700,40,380},{11400,-850,40,300,380},{11400,-150,40,300,380},
    {10500,-180,220,160,130},{10900,-180,160,180,160}
};
constexpr bool LandingOpen(unsigned s){return Valid(s)&&Has(s,Uniform);}
constexpr float Telegraph=1.15f, Recovery=2.4f, Cooldown=.85f;
// Preserve the original opening cycle. Later cycles vary rhythm and position,
// never shortening the initial warning. Values are provisional Normal tuning.
constexpr float TelegraphFor(unsigned hits){return hits==0?Telegraph:hits==1?1.25f:1.35f;}
constexpr float RecoveryFor(unsigned hits){return hits==0?Recovery:hits==1?2.15f:1.9f;}
constexpr float CooldownFor(unsigned hits){return hits==0?Cooldown:hits==1?1.5f:1.65f;}
constexpr int RepositionY(unsigned hits){return hits==0?0:hits==1?-180:180;}
constexpr float RepositionSpeed=240.f;
enum class Phase { Ready, Telegraphing, Recovering, Cooling, Defeated };
enum class Event { None, Aim, Strike };
struct Encounter {
    Phase State=Phase::Ready;
    float Left=0;
    unsigned Hits=0;
    bool HitThisWindow=false;
    bool Won()const{return State==Phase::Defeated;}
    Event Step(float dt,bool engaged,bool visible,float extraWarning=0.f){
        if(Won()||!std::isfinite(dt)||dt<=0)return Event::None;
        if(!engaged){State=Phase::Ready;Left=0;HitThisWindow=false;return Event::None;}
        if(State==Phase::Ready){
            if(!visible)return Event::None;
            State=Phase::Telegraphing;Left=TelegraphFor(Hits)+std::clamp(extraWarning,0.f,.55f);return Event::Aim;
        }
        Left-=dt;
        if(Left>0)return Event::None;
        if(State==Phase::Telegraphing){
            State=Phase::Recovering;Left=RecoveryFor(Hits);HitThisWindow=false;return Event::Strike;
        }
        if(State==Phase::Recovering){State=Phase::Cooling;Left=CooldownFor(Hits);}
        else if(State==Phase::Cooling){State=Phase::Ready;Left=0;}
        return Event::None;
    }
    bool Hit(){
        if(State!=Phase::Recovering||HitThisWindow)return false;
        HitThisWindow=true;
        if(++Hits>=3){State=Phase::Defeated;Left=0;}
        return true;
    }
};
constexpr bool CanStrike(bool visible,double deltaFromAim){return visible&&deltaFromAim<=110.;}
}
