#pragma once
#include <initializer_list>

// Independent of the engine so the art can be inspected without a cook.
// Centimetres, Z up. Box angles are pitch and roll in degrees.
namespace Foundry
{
enum Finish { Black, Iron, Zinc, Stone, Chalk, Petrol, Rust, Amber, Linen, Lamp, Moss, Visor, Denim, Skin, Umber, Hair, Olive, Navy, Lip, LipDark, Iris, Water, Count };
constexpr unsigned Palette[] = {
    0x10171b,0x28363c,0x637479,0x8b9290,0xd3d2bf,0x235055,
    0xae4223,0xffa22c,0x94937a,0xeaffff,0x485849,0x72e2da,
    0x356da0,0xb97957,0x774634,0x292322,0x344638,0x1e3952,0x995a49,0x643735,0x42372b,0x294b4e
};

template<class B> void Panel(B& Box, int Index)
{
    Box(Iron,0,0,90,39,289,380);
    for(int S : {-1,1})
    {
        for(int I=-2; I<=2; ++I)
        {
            const double Y=I*56;
            Box(I==0 ? Stone : Zinc,S*20,Y,90,2,55,322);
            for(int Z : {-55,215})
                Box(Iron,S*21.5,Y,Z,1,34,3);
        }
        for(int T : {-1,1})
        {
            Box(Black,S*22,T*132,90,4,22,380);
            Box(Rust,S*25,T*130,90,2,8,380);
            for(int Z=-82; Z<265; Z+=26)
                Box(Amber,S*26,T*130,Z,1,8,9,0,30);
            // Paired inward chevrons.
            for(int K : {-1,1})
                Box(Chalk,S*22,T*82,44+K*10,1,7,30,0,T*K*39);
        }
        Box(Iron,S*22,0,48,2,66,76);
        for(int I=-2; I<=2; ++I)
            Box(Black,S*24,0,48+I*10,3,50,5,12);
        Box(Amber,S*24,0,99,2,64,5);
        for(int I=0; I<Index; ++I)
            Box(Chalk,S*22,(I-(Index-1)*.5)*17,151,1,10,51,0,12);
        for(int Z : {-84,260})
            Box(Black,S*22,0,Z,5,240,24);
    }
}

template<class B> void Bunk(B& Box)
{
    for(int S : {-1,1})
    {
        Box(Iron,0,S*42,7,180,6,12);
        for(int T : {-1,1})
        {
            Box(Iron,85*T,41*S,-10,6,6,54);
            Box(Black,85*T,41*S,-34,9,9,6);
        }
    }
    Box(Zinc,0,0,10,178,82,5);
    Box(Linen,0,0,21,176,83,16);
    Box(Chalk,-65,0,33,39,66,9,-4);
    Box(Moss,35,0,24,104,87,18);
    for(int X : {-11,-6,70})
        Box(Linen,X,0,24,2,88,19);
}

template<class B,class L> void Hall(B& Box,L Light)
{
    Box(Black,75,0,-104,2650,1000,5);
    Box(Black,75,0,285,2650,1000,10);
    for(int I=0; I<22; ++I)
    {
        const int X=-1190+120*I;
        for(int J=0; J<8; ++J)
        {
            const int Y=-420+120*J;
            Box((I*13+J*7)%9==0 ? Zinc : Stone,X,Y,-101,119,119,2);
            Box(Iron,X,Y,278,119,119,5);
        }
        for(int S : {-1,1})
        {
            Box(Black,X,S*492,90,120,24,380);
            Box(Stone,X,S*479,160,119,4,230);
            Box(Petrol,X,S*479,-28,119,4,142);
            Box(Chalk,X,S*476,38,119,3,6);
            Box(Iron,X,S*474,-90,120,8,20);
            for(int Z : {68,202})
                for(int T : {-1,1}) Box(Zinc,X+T*43,S*476,Z,4,2,4);
            Box(Black,X,S*366,-99.7,120,27,.5);
            for(int K=-5; K<5; ++K) Box(Iron,X+K*12,S*366,-99,6,26,1);
            Box(Amber,X,S*342,-99.7,119,4,.5);
            Box(Chalk,X,S*110,-99.7,89,3,.5);
            if(I%3==1)
            {
                Box(Iron,X,S*463,90,25,33,380);
                Box(Zinc,X,S*445,90,13,4,380);
                Box(Black,X,0,254,25,953,33);
                Box(Iron,X,0,237,31,953,4);
            }
        }
    }
    for(int X : {-1250,1400,-300,470})
    {
        const bool End=X==-1250;
        if(End) Box(Iron,X,0,90,40,291,380);
        for(int S : {-1,1})
        {
            Box(Black,X,S*322,90,40,354,380);
            for(int T : {-1,1})
            {
                for(int K=0; K<4; ++K)
                {
                    const int Y=S*(188+86*K);
                    Box(Stone,X+T*21,Y,156,3,85,238);
                    Box(Petrol,X+T*21,Y,-30,3,85,133);
                    Box(Chalk,X+T*23,Y,32,2,85,7);
                }
                Box(Iron,X+T*25,S*157,90,10,24,380);
                Box(Iron,X+T*25,S*317,116,9,139,82);
                for(int K=-3; K<=3; ++K)
                    Box(Black,X+T*31,S*317,116+K*10,7,128,5,16);
                Box(Rust,X+T*26,S*223,90,7,8,380);
                for(int Z : {-70,25,156,222})
                    Box(Iron,X+T*27,S*223,Z,10,13,7);
                Box(Iron,X+T*25,S*322,-89,8,350,22);
            }
        }
    }
    for(int S : {-1,1})
    {
        for(int J=0; J<3; ++J)
        {
            const int Y=S*(272+J*29);
            Box(J==1 ? Rust : Zinc,75,Y,213,2620,18,18);
            for(int X=-1160; X<1370; X+=180)
                Box(Black,X,Y,213,7,22,22);
        }
        Box(Iron,75,S*181,222,2620,32,17);
        for(int X=-1190; X<1340; X+=60)
            Box(Black,X,S*181,212,35,25,5);
    }
    for(int X : {-755,80,920})
    {
        for(int S : {-1,1})
        {
            Box(Black,X,S*83,223,207,36,22);
            for(int T : {-1,1}) Box(Lamp,X,S*83+T*7,210,180,5,5);
            for(int T : {-1,1}) Box(Zinc,X+T*94,S*83,211,6,34,9);
        }
        Light(X,0,184,0xb7ecff,4200,605,true);
        Light(X-315,0,117,0xa8d4e6,1550,440,false);
        Light(X,330,98,0xff9752,1250,385,false);
        Light(X,-332,88,0x72daca,900,380,false);
    }
    for(int X : {-300,470,1400})
    {
        Box(Iron,X-45,0,244,15,17,80);
        Box(Black,X-45,0,203,32,170,20);
        Box(Amber,X-62,0,203,3,145,9);
        Light(X-100,0,163,0xff8839,1100,335,false);
        for(int S : {-1,1})
            for(int I=0; I<9; ++I)
                Box(Amber,X-61,S*(10+I*14),-99.5,34,7,.7,0,0,S*30);
    }
    // Recessed end panels and a striped threshold.
    for(int X : {-1228})
        for(int S : {-1,1})
        {
            Box(Petrol,X,S*70,80,5,135,343);
            Box(Amber,X,S*8,80,8,5,341);
        }
}
}
