#pragma once
#include "Tideworks.h"
#include "Foundry.h"

// Original extension for the mission map only. The standalone pump-hall
// study has a different perimeter and retains the crew clock room.
namespace Gallery
{
using Tideworks::Rect;
inline constexpr Rect Doors[]={{2680,-1200,280,40,380},{4180,-1200,280,40,380}};
inline constexpr Rect IssueCabinet{4700,-1790,110,180,196};
constexpr bool IsCabinet(const Rect& r){
    return r.X==IssueCabinet.X && r.Y==IssueCabinet.Y;
}
inline constexpr Rect Desk{3800,-1760,162,76,118};
inline constexpr Rect Walls[]={
    {1960,-1200,1160,40,380},{3430,-1200,1220,40,380},
    {4840,-1200,1040,40,380},{5490,-1200,260,40,380},
    {2400,-1550,40,740,380},{5360,-1550,40,740,380},
    {3880,-1900,3000,40,380},
    {3060,-1300,100,180,172},{3340,-1780,174,200,242},
    IssueCabinet,Desk
};
constexpr bool Replaced(const Rect& R){return R.Y==-1200 && R.W==4240;}
constexpr bool West(unsigned S){return (S&Tideworks::Record)||((S&Tideworks::Tag)&&(S&Tideworks::Intake));}
constexpr bool East(unsigned S,bool Crew){return (S&Tideworks::Record)||(West(S)&&Crew);}
constexpr bool Inside(double X,double Y){return Y< -1200 && X>2400 && X<5360;}
constexpr unsigned Connect(unsigned S){
    return West(S)&&(S&Tideworks::Tag)?S|Tideworks::Override:S;
}
constexpr bool ValidLine(unsigned S){
    return Tideworks::Valid(S)&&West(S)&&(S&(Tideworks::Override|Tideworks::Record));
}
// A crew connection can change both the route and the crew flag, or just
// the flag when the archive already opened the gallery.
template<class Save>
bool CommitProgress(unsigned& service,bool& crew,unsigned next,bool connect,Save save){
    if(!Tideworks::Valid(service)||!Tideworks::Valid(next)||(next&service)!=service)return false;
    if(connect){
        if(crew||!West(service)||next!=Connect(service)||!ValidLine(next))return false;
    }else if(next==service)return false;
    const unsigned previous=service;
    const bool previousCrew=crew;
    service=next;
    crew=crew||connect;
    if(save())return true;
    service=previous;
    crew=previousCrew;
    return false;
}
constexpr Tideworks::Point Resume(unsigned S,unsigned Mission,bool Crew){
    if(Crew&&ValidLine(S)&&!(S&Tideworks::Quay))return {3800,-1570};
    return Tideworks::Anchor(S,Mission);
}
constexpr unsigned Enter(unsigned S,double X,double Y){
    return Inside(X,Y)?S:Tideworks::Enter(S,X);
}
template<class B,class L> void Art(B& Box,L Light)
{
    using namespace Foundry;
    Box(Black,3880,-1550,-105,3000,700,9);
    Box(Iron,3880,-1550,289,3000,700,18);
    for(int I=0;I<30;++I){
        int X=2430+100*I;
        for(int J=0;J<7;++J)Box((I+J)%5?Zinc:Stone,X,-1250-J*100,-101,99,99,2);
        Box(Amber,X,-1460,-99.5,83,5,.7);
        Box(Black,X,-1850,202,100,26,31);
        if(I%4==0){
            Box(Iron,X,-1550,243,26,695,66);
            for(int S:{-1,1})Box(Lamp,X+S*9,-1530,207,6,175,4);
        }
    }
    for(const auto& W:Walls){
        // The independently dressed locker owns its own shell and contents.
        if(IsCabinet(W))continue;
        if(W.X==4840){
            // A glazed observation bay. Continuous collision and low sill.
            Box(Petrol,W.X,W.Y,-59,W.W,W.D,82);
            Box(Iron,W.X,W.Y,214,W.W,W.D,132);
            for(int K=-4;K<=4;++K)Box(Black,4840+K*127,-1200,65,12,43,166);
            for(int Z:{-18,147})Box(Amber,4840,-1200,Z,1040,48,5);
        }else{
            Box(W.H==380?Petrol:Iron,W.X,W.Y,W.H*.5-100,W.W,W.D,W.H);
            Box(Black,W.X,W.Y,-91,W.W+2,W.D+2,18);
            Box(W.H==380?Linen:Amber,W.X,W.Y,W.H==380?41:W.H-118,W.W+3,W.D+3,7);
        }
    }
    // Crew patchboard, paired tape spools and three horizontal bus bars.
    Box(Black,3800,-1858,91,276,38,147);
    for(int K=0;K<3;++K)Box(Amber,3800,-1836,130+K*11,242,5,4);
    for(int S:{-1,1}){
        for(int A=0;A<180;A+=30)Box(Zinc,3800+S*68,-1831,78,72,6,16,A);
        Box(Black,3800+S*68,-1826,78,18,8,18);
        for(int I=0;I<5;++I)Box(I%2?Rust:Chalk,3800+S*(14+13*I),-1750,22,8,35,7);
    }
    // Archive light box below the observation window. The bars on the
    // glass line up with the four marks on the record reader below.
    Box(Black,4780,-1110,138,130,18,62);
    for(int I=0;I<4;++I)Box(Lamp,4744+I*24,-1123,138,11,8,40);
    Light(4780,-1010,118,0xffbd6e,1700,344,false);
    for(int I=0;I<14;++I){
        Box(Iron,2920+I*155,-1820,164,8,106,12);
        Box(Zinc,2920+I*155,-1850,147,9,67,6);
    }
    for(int I=0;I<3;++I){
        Box(I==1?Rust:Zinc,3880,-1830+I*25,174,2910,18,18);
        for(int K=0;K<14;++K)Box(Black,2920+K*155,-1830+I*25,174,7,23,23);
    }
    for(auto Door:Doors){
        for(int S:{-1,1}){
            const int y=Door.Y+S*(Door.D/2+17);
            Box(Black,Door.X,y,190,120,9,68);
            Box(Iron,Door.X,y,251,12,7,59);
            for(int K=-1;K<=1;++K)Box(Amber,Door.X+K*25,y+S*6,190,12,4,50);
        }
        for(int S:{-1,1})Box(Black,Door.X+S*144,Door.Y,90,10,56,380);
        for(int K=0;K<3;++K)Box(Lamp,Door.X+(K-1)*23,Door.Y+40, -99,9,76,1);
    }
    for(int X:{2670,3270,4480,5110})Light(X,-1510,165,0xa5dbf9,2400,495,false);
    Light(3800,-1640,122,0xffab61,2100,374,false);
}
}
