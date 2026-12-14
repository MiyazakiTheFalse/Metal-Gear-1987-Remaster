#pragma once
#include "Tideworks.h"
#include "Foundry.h"
#include <cmath>

namespace Foundry
{
// One instanced batch for all fixed equipment. Moving shutters and live
// controls have their own owners so a state change never rebuilds the room.
template<class B,class L> void Annex(B Box,L Light,bool Connected=false)
{
    Box(Black,3500,0,-105,4200,2400,9);
    Box(Iron,3500,0,289,4200,2400,18);
    for(int I=0;I<21;++I)
    {
        const int X=1500+200*I;
        for(int J=-6;J<6;++J)
            Box((I+J)%4 ? Zinc : Stone,X,100+200*J,-101,199,199,2);
        if(I%3==0)
        {
            Box(Black,X,0,257,22,2380,44);
            for(int Y : {-800,0,800}) Box(Lamp,X,Y,230,20,165,8);
        }
    }
    for(int S : {-1,1})
    {
        for(int I=0;I<(S==1?2:1);++I)
        {
            const int Y=S*(1020+I*53);
            Box(S==1 ? Petrol : Rust,3500,Y,183,4140,33,33);
            for(int X=1510;X<5570;X+=300) Box(Iron,X,Y,183,11,41,41);
        }
    }
    for(const auto& R : Tideworks::Blocks)
    {
        if(R.Gate || (Connected && (R.Y==1200 || R.X<1400 || R.X==5600 || R.X==5460))) continue;
        const Finish Tone=R.H<160 ? Zinc : (R.Y<0 ? Petrol : Iron);
        Box(Tone,R.X,R.Y,R.H*.5-100,R.W,R.D,R.H);
        Box(Black,R.X,R.Y,-91,R.W+2,R.D+2,18);
        Box(Black,R.X,R.Y,R.H-107,R.W+2,R.D+2,13);
        Box(R.H<160 ? Amber : Chalk,R.X,R.Y,R.H<160 ? R.H-121 : 34,R.W+3,R.D+3,6);
        if(R.H>160)
            for(int S : {-1,1})
                Box(Zinc,R.X+S*(R.W*.5-7),R.Y,R.H*.5-100,12,R.D+4,R.H);
    }
    // Flanged risers at the dogleg and a gauge bank facing the entry.
    for(int S : {-1,1})
    {
        for(int K=-1;K<=1;++K)
        {
            Box(Black,1851,S*142+K*34,26,6,27,155);
            Box(Zinc,1846,S*142+K*34,31,5,7,123);
            Box(Amber,1840,S*142+K*34,42+K*25,9,25,10);
        }
        for(int K=0;K<2;++K)
        {
            const int X=K==0 ? 2620 : 3230;
            const int Y=(K==0 ? 628 : 948)+S*116;
            for(int H : {-73,-28,89,133}) Box(Black,X-71,Y,H,25,51,9);
            Box(Rust,X-70,Y,32,19,36,239);
        }
    }
    for(int X : {2460,3390,4780})
    {
        Box(Black,X,-1167,86,204,25,135);
        for(int Z=38;Z<=137;Z+=12) Box(Zinc,X,-1150,Z,189,16,5);
    }
    // Count marks on the intake manifold and above each lane.
    for(int Lane : {-1,1,0})
    {
        const int CountBars=Lane<0 ? 1 : (Lane>0 ? 2 : 3);
        const int Y=Lane*800;
        const Finish Paint=Lane<0 ? Amber : (Lane>0 ? Visor : Chalk);
        for(int X : {2130,3060,3920})
        {
            Box(Black,X,Y,185,18,213,73);
            Box(Iron,X,Y,250,12,18,64);
            for(int I=0;I<CountBars;++I)
                Box(Paint,X-11,Y+30*I-15*(CountBars-1),185,5,15,49);
        }
        for(int X=1570; X<4170; X+=165)
            for(int I=0;I<CountBars;++I)
                Box(Paint,X,Y+I*15,-99.6,115,7,.6);
        for(int X : {1780,2820,3720,4540,5370})
            Light(X,Y,157,Lane<0?0xffc185:(Lane>0?0x90deea:0xeefaff),3400,655,false);
    }
    for(int S : {-1,1})
    {
        Box(Amber,5410,800+S*180,90,8,21,374);
        for(int K=0;K<3;++K)
            Box(Lamp,5406,800+S*54,60+K*48,9,112,14,0,S*21);
        for(int X=4230;X<=5310;X+=120)
            Box(Amber,X,800+S*33,-99.6,70,10,.6,0,0,-S*32);
    }
}

template<class B> void Console(B Box,int Bars,bool Used)
{
    Box(Black,0,0,0,50,50,124);
    Box(Iron,0,0,19,53,53,65);
    Box(Used?Petrol:Amber,0,0,57,54,54,9);
    const Finish Glow=Used?Zinc:Lamp;
    for(int S : {-1,1})
    {
        for(int K=0;K<Bars;++K)
        {
            const int Offset=8*K-4*(Bars-1);
            Box(Glow,S*28,Offset,26,3,4,24);
            Box(Glow,Offset,S*28,26,4,3,24);
        }
        Box(Used?Visor:Amber,0,S*42,-61,85,5,1);
        Box(Used?Visor:Amber,S*42,0,-61,5,85,1);
    }
    if(Bars==2)
    {
        // Low horizontal eight-sided handwheel.
        for(int K=0;K<8;++K)
        {
            const double A=K*.7853981633974483;
            Box(Used?Zinc:Rust,21*std::cos(A),21*std::sin(A),74,5,19,5,0,0,K*45);
        }
        for(int A : {0,60,120}) Box(Iron,0,0,74,40,4,4,0,0,A);
    }
    if(!Used) Box(Lamp,0,0,66,17,17,10);
}
}
