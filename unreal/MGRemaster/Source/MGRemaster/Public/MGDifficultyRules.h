#pragma once
namespace Difficulty {
enum class Mode : unsigned char {Easy,Normal,Hard};
constexpr Mode Decode(int value){return value==0?Mode::Easy:value==2?Mode::Hard:Mode::Normal;}
struct Profile {float Vision,Hearing;bool Radar;};
constexpr Profile Rules(Mode m){
    return m==Mode::Easy?Profile{.80f,.85f,true}:m==Mode::Hard?Profile{1.15f,1.10f,false}:Profile{1.f,1.f,true};
}
constexpr bool RadarAvailable(Mode m,bool assist){return assist||Rules(m).Radar;}
constexpr int Cycle(int value,int count,int delta){return (value+(delta<0?count-1:1))%count;}
struct Preferences{
    int Sensitivity=1;
    bool InvertY=false,AutomaticHints=true,RadarAssist=false;
    void Normalize(){if(Sensitivity<0||Sensitivity>2)Sensitivity=1;}
    float LookScale()const{return Sensitivity==0?.65f:Sensitivity==2?1.4f:1.f;}
    float PitchScale()const{return LookScale()*(InvertY?-1.f:1.f);}
    void Change(int row){
        switch(row){
        case 0:Sensitivity=Cycle(Sensitivity,3,1);break;
        case 1:InvertY=!InvertY;break;
        case 2:AutomaticHints=!AutomaticHints;break;
        case 3:RadarAssist=!RadarAssist;break;
        }
    }
};
}
