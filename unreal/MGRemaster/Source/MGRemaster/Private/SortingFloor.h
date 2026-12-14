#pragma once
#include "Foundry.h"
#include "Tideworks.h"

namespace Sorting
{
using Tideworks::Rect;
inline constexpr Rect Walls[]={
    {-3400,0,40,2240,550},{-1700,-1100,3400,40,550},{-1700,1100,3400,40,550},
    {-1700,-365,70,450,470},{-1700,365,70,450,470},
    {-2550,-920,300,300,206},{-2450,630,380,190,132},
    {-820,-680,320,210,178},{-690,860,420,230,210},
    {-1220,426,200,260,106}
};
inline constexpr Rect Gate{-1700,0,48,280,380};
inline constexpr Rect Posts[]={{-1990,-990,100,80,118},{-1460,990,100,80,118}};
struct Passage {
    bool Weighed=false, Heard=false;
    int Focus=-1;
    double Rise=0, Caption=0;
    const char* Line="Vale   /   Car 047. The scales keep a copy of every load.";
    bool Used(int I)const{return I==0?Weighed:Heard;}
    bool Use(int I){
        if(I<0||I>1||Used(I))return false;
        if(I==0){
            Weighed=true;
            Line="047   /   Net weight zero. Len signed the carbon at 22:50. Seal copied.";
        }else{
            Heard=true;
            Line="Dispatch   /   Len, collect 047 at Return.   Vale   /   I can make that call at Intercom.";
        }
        Caption=5;
        return true;
    }
    void Step(double Dt,bool Tag){
        Caption=Caption>Dt?Caption-Dt:0;
        if(Tag||Weighed){Rise+=Dt*240;if(Rise>360)Rise=360;}
    }
};
template<class B,class L> void Art(B Box,L Light){
    using namespace Foundry;
    Box(Iron,-1700,0,550,3400,2200,18);
    for(auto A:Walls){
        bool Cargo=A.H<300;
        Box(Cargo?Umber:Petrol,A.X,A.Y,A.H*.5,A.W,A.D,A.H);
        if(Cargo){
            for(int S:{-1,1}){
                Box(Black,A.X+A.W*.32*S,A.Y,A.H*.5,11,A.D+4,A.H+4);
                Box(Zinc,A.X,A.Y+A.D*.34*S,A.H*.5,A.W+3,6,A.H+3);
            }
            Box(Linen,A.X-A.W*.5-2,A.Y,64,3,67,39);
            for(int J=0;J<5;++J)Box(Black,A.X-A.W*.5-4,A.Y+J*6-19,62,2,3,17);
        }
    }
    for(int I=0;I<34;++I){
        int X=-3350+100*I;
        for(int J=0;J<11;++J)Box((I+J)%3?Iron:Zinc,X,J*200-1000,.1,99,199,.2);
        for(int S:{-1,1}){
            Box(Black,X,S*108,1,100,16,2);
            Box(Zinc,X,S*108,2,100,6,2);
            Box(Amber,X,S*700,1,78,8,1);
            Box(Iron,X,S*1067,95,100,22,175);
            Box(Zinc,X,S*1050,190,100,20,12);
            if(I%4==0){
                Box(Black,X,S*1050,282,27,74,530);
                Box(Amber,X,S*1010,209,18,6,65);
            }
        }
        if(I%6==2){
            Box(Black,X,0,506,36,2160,61);
            for(int S:{-1,1}){
                Box(Lamp,X,570*S,470,19,250,6);
                Light(X,570*S,396,S==1?0xffad60:0xa1e8ff,3400,830,false);
            }
        }
    }
    for(int S:{-1,1}){
        Box(Black,-1700,152*S,218,112,25,435);
        Box(Amber,-1700,170*S,199,120,15,398);
        for(int J=0;J<3;++J)Box(Lamp,-1740,363*S,230+J*21,10,130,8);
        for(int J=0;J<9;++J)Box(Iron,-1700,383*S,18+J*18,82,380,12);
    }
    // Recessed weighbridge with guide rails continuing through the shutter.
    Box(Black,-2370,0,1,820,374,1);
    for(int J=0;J<16;++J){
        int X=-2745+J*50;
        Box(Zinc,X,0,2,47,190,2);
        for(int S:{-1,1})Box(J%2?Black:Amber,X,150*S,2,50,44,2);
    }
    // Paper emerging from the scale printer and a suspended handset.
    Box(Linen,-1990,-947,106,39,6,35);
    for(int J=0;J<5;++J)Box(Black,-1990,-943,95+J*5,24,1,2);
    Box(Black,-1460,937,102,58,11,11);
    for(int S:{-1,1})Box(Black,-1460+S*28,942,102,14,20,22);
    Box(Iron,-1700,0,424,120,365,88);
    for(int I=0;I<2;++I){
        auto P=Posts[I];
        Box(Petrol,P.X,P.Y,59,100,80,118);
        Box(Black,P.X,P.Y,131,95,59,30);
        Box(Lamp,P.X,P.Y+(I?-31:31),131,64,4,13);
        Box(Amber,P.X,P.Y,196,12,16,100);
        for(int J=0;J<=I;++J)Box(Lamp,P.X+J*31-I*15,P.Y,250,20,20,36);
        Light(P.X,P.Y+(I?-100:100),208,0xffde91,850,335,false);
    }
}
}
