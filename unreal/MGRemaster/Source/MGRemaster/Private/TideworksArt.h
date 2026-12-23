#pragma once
#include "Tideworks.h"
#include "MaintenanceGallery.h"
#include "Foundry.h"
#include "WorksFittings.h"
#include <cmath>

namespace Foundry
{
// Keep the first three rooms on the hall actor. Their collision comes from
// the same rectangles as the route checks, including the usable desk.
template<class B,class L> void RescueFixtures(B& Box,L Light)
{
    for(const auto& R:Tideworks::Blocks){
        if(R.X>=1400)continue;
        if(R.X==Tideworks::Screen.X){
            // Suspended privacy screen with a rolled hem and a quiet edge.
            Box(Iron,R.X,R.Y,121,11,R.D+8,9);
            for(int S:{-1,1}){
                Box(Zinc,R.X,R.Y+S*94,175,4,5,103);
                Box(Iron,R.X,R.Y+S*94,228,22,18,8);
            }
            for(int I=0;I<17;++I){
                const int Y=R.Y-96+12*I;
                const int X=R.X+(I%2?5:-5);
                Box(Zinc,X,Y,111,5,4,15);
                Box(I%2?Petrol:Olive,X,Y,12,8,13,188);
                Box(Linen,X,Y,-76,9,13,7);
                Box(Chalk,X,Y,61,9,13,3);
            }
        }else if(R.X==Tideworks::DocketDesk.X){
            Box(Iron,R.X,R.Y,-51,R.W-6,R.D-4,98);
            Box(Zinc,R.X,R.Y,-2,R.W,R.D,4);
            Box(Black,R.X,R.Y,-.2,R.W-6,R.D-5,1);
            for(int K:{-1,1})for(int J=0;J<3;++J){
                Box(Petrol,R.X+K*48,-365,-18-29*J,91,4,27);
                Box(Zinc,R.X+K*48,-362,-16-29*J,27,4,4);
                Box(Linen,R.X+K*48-28,-362,-16-29*J,17,3,8);
            }
            // Carbon copy, corner tabs, ruled lines and stamp.
            Box(Rust,25,-394,1.3,52,48,2,0,0,-7);
            Box(Linen,24,-394,2.8,46,42,1);
            Box(Chalk,25,-393,3.5,41,39,.6);
            for(int J=0;J<6;++J)Box(Iron,21,-406+4*J,4,24,.6,.2);
            Box(Rust,36,-381,4,12,5,.3,0,0,13);
            for(int J=0;J<6;++J)Box(J%2?Umber:Linen,90,-424,2+J*4,41,31,3.8,0,0,J*2);
            Box(Iron,-39,-427,3,30,24,6);
            Box(Zinc,-39,-430,32,4,4,57);
            Box(Iron,-17,-430,60,49,6,6);
            Box(Petrol,8,-424,57,52,19,11);
            Box(Lamp,8,-423,50,47,15,3);
            Light(8,-401,39,0xffaf69,380,194,false);
        }else{
            if(R.X==Tideworks::TagLocker.X && R.Y==Tideworks::TagLocker.Y)
                WorksArt::RackBadge(Box,R);
            if(R.W==180 && R.D==70 && R.H==120)
                Industrial::Emit(Box,Industrial::StoresBin,R.X,R.Y,R.H*.5-100,R.W,R.D,R.H);
            else
                Box(R.H>150?Petrol:Iron,R.X,R.Y,R.H*.5-100,R.W,R.D,R.H);
            for(int Z:{-94,R.H-106})Box(Black,R.X,R.Y,Z,R.W+2,R.D+2,11);
            for(int S:{-1,1}){
                const double Y=R.Y+S*R.D*.5;
                for(int K=0;K<4;++K)Box(Black,R.X,Y,R.H-129-K*6,R.W*.72,3,3);
                Box(Linen,R.X,Y,-51,R.W*.38,4,14);
                Box(Amber,R.X,Y,-51,R.W*.24,5,3);
                Box(Zinc,R.X+S*(R.W*.5-6),R.Y,R.H*.5-100,7,R.D+4,R.H);
            }
        }
    }
    // Seven-segment enamel transfer plaque facing the player from the desk.
    Box(Black,118,-469,93,171,8,73);
    Box(Amber,118,-463,62,166,4,4);
    const int Masks[]={63,102,7};
    for(int I=0;I<3;++I){
        const int X=79+39*I;
        for(int K=0;K<7;++K){
            if(!(Masks[I]&(1<<K)))continue;
            const int DX[]={0,12,12,0,-12,-12,0};
            const int DZ[]={24,12,-12,-24,-12,12,0};
            Box(Chalk,X+DX[K],-463,96+DZ[K],DX[K]?4:23,5,DX[K]?22:4);
        }
    }
    for(int S:{-1,1}){
        Box(Rust,118+S*77,-463,96,4,5,49);
        for(int K=0;K<7;++K)Box(Zinc,118+S*77,-460,75+K*7,6,2,2);
    }
    // Guide the eye around the screen, with tungsten at the record and
    // cooler light on the far side. Nothing spans the walkable aperture.
    for(int I=0;I<6;++I)Box(Linen,-225+I*52,-123,-99.5,37,5,.7);
    Light(37,-259,104,0xffb671,1050,362,false);
    Light(238,116,120,0x8bd9ed,1320,354,false);
}

// One instanced batch for all fixed equipment. Moving shutters and live
// controls have their own owners so a state change never rebuilds the room.
template<class B,class L> void Annex(B& Box,L Light,bool Connected=false)
{
    if(!Connected)Gallery::Art(Box,Light);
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
        if(R.Gate || R.X==5600 || R.X<1400 || (!Connected&&Gallery::Replaced(R)) || (Connected && (R.Y==1200 || R.X==5600 || R.X==5460))) continue;
        const Finish Tone=R.H<160 ? Zinc : (R.Y<0 ? Petrol : Iron);
        Box(Tone,R.X,R.Y,R.H*.5-100,R.W,R.D,R.H);
        Box(Black,R.X,R.Y,-91,R.W+2,R.D+2,18);
        Box(Black,R.X,R.Y,R.H-107,R.W+2,R.D+2,13);
        Box(R.H<160 ? Amber : Chalk,R.X,R.Y,R.H<160 ? R.H-121 : 34,R.W+3,R.D+3,6);
        if(R.H>160)
            for(int S : {-1,1})
                Box(Zinc,R.X+S*(R.W*.5-7),R.Y,R.H*.5-100,12,R.D+4,R.H);
    }
    // Surface-mounted conduit clamps on the existing overhead pipe runs.
    // Small original dressing, not an extra switch or climbable obstacle.
    for(int X:{1670,2270,2870,3470,4070,4670,5270})
        for(int S:{-1,1}){
            Box(Zinc,X,S*1020,183,10,45,45);
            Box(Iron,X,S*1020,207,10,9,23);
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
    for(int X : {2400,3390,4780})
    {
        if(!Connected&&X==4780)continue;
        Box(Black,X,-1167,86,204,25,135);
        for(int Z=38;Z<=137;Z+=12) Box(Zinc,X,-1150,Z,189,16,5);
    }
    // Count marks on the intake manifold and above each lane.
    for(const auto& Gate:Tideworks::Blocks)
    {
        if(!Gate.Gate)continue;
        const int Lane=Gate.Gate==Tideworks::Relay?-1:(Gate.Gate==Tideworks::Wheel?1:0);
        const int CountBars=Lane<0 ? 1 : (Lane>0 ? 2 : 3);
        const int Y=Gate.Y;
        const Finish Paint=Lane<0 ? Amber : (Lane>0 ? Visor : Chalk);
        WorksArt::LaneSigns(Box,Gate,CountBars,Paint);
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

// Original dimensions/pivots are the invariant for both authored housing
// meshes and cube fallback. Indicators remain the same separate geometry.
template<class B> void ConsoleBody(B& Box)
{
    Box(Black,0,0,0,50,50,124);
    Box(Iron,0,0,19,53,53,65);
}
template<class B> void ConsoleIndicators(B& Box,int Bars,bool Used)
{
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
template<class B> void Console(B& Box,int Bars,bool Used)
{
    ConsoleBody(Box);
    ConsoleIndicators(Box,Bars,Used);
}
}
