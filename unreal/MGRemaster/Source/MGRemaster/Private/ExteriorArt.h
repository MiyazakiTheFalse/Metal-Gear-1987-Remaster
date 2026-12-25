#pragma once
#include "Foundry.h"
#include "../Public/MGExteriorRules.h"
#include <cmath>
namespace ExteriorArt {
using namespace Foundry;
template<class B> void Dress(B& Box){
    Box(Stone,-10850,0,-150,2500,2000,100);
    Box(Petrol,-10350,-400,-97,1300,1000,2);
    for(int X=-10950;X<-9700;X+=125)
        for(int Y=-850;Y<100;Y+=150)
            Box((X+Y)%3?Petrol:Denim,X,Y,-95,85,5,1,0,0,(Y%2?8:-8));
    for(const auto& P:Exterior::Blocks){
        const bool Truck=P.H==220;
        Box(Truck?Olive:Stone,P.X,P.Y,-100+P.H*.5,P.W,P.D,P.H);
        if(Truck){
            Box(Iron,P.X,P.Y,-89,P.W+2,P.D+2,22);
            Box(Moss,P.X,P.Y,106,P.W+2,P.D+2,10);
        }else Box(Iron,P.X,P.Y,-100+P.H-6,P.W+2,P.D+2,12);
    }
    for(int X:{-11450,-10050}){
        Box(Moss,X,650,142,600,300,24);
        Box(Olive,X-390,650,-5,180,260,190);
        Box(Black,X-481,650,35,4,220,64);
        Box(Visor,X-484,650,42,3,208,43);
        Box(Iron,X-487,650,-75,8,258,14);
        for(int S:{-1,1}){
            Box(Linen,X-486,650+S*100,-41,5,28,21);
            Box(Rust,X+296,650+S*130,-25,5,14,30);
            for(int A:{-210,180}){
                for(int I=0;I<12;++I){
                    const double T=I*.5235987755982988;
                    Box(Black,X+A+31*std::sin(T),650+S*165,-65+31*std::cos(T),22,40,22,I*30);
                }
                Box(Zinc,X+A,650+S*187,-65,29,6,29);
            }
            Box(Zinc,X+280,650+S*140,5,12,16,210);
        }
        for(int A=-240;A<=240;A+=80)
            Box(Zinc,X+A,650,155,9,292,5);
        for(int A=-240;A<=240;A+=60)
            Box(Chalk,X+A,650,-99,2,238,1);
    }
    for(int X=-12000;X<-9700;X+=180){
        Box(Amber,X,365,-98,105,9,2);
        Box(Chalk,X,-940,-98,95,7,2);
    }
    // Retaining wall construction details, contained within its collision footprint.
    for(int Y=-180;Y<=180;Y+=60){
        Box(Iron,-11521,Y,20,2,3,216);
        Box(Zinc,-11522,Y,126,3,8,8);
    }
    Box(Stone,-11500,0,141,44,424,8);
    Box(Iron,-11521,0,-83,2,420,26);
    // Flush road drainage, expansion joints and loading apron markings.
    for(int X=-11950;X<-9700;X+=150){
        Box(Iron,X,385,-98,100,18,2);
        for(int A=-42;A<=42;A+=14)
            Box(Black,X+A,385,-96.8,4,15,.4);
        Box(Iron,X,150,-98,2,330,1);
    }
    // Vehicle-specific details: door seams, hinges, handles and rear reflectors.
    for(int X:{-11450,-10050}){
        for(int S:{-1,1}){
            Box(Black,X-390,650+S*131,15,2,1,145);
            Box(Zinc,X-353,650+S*132,32,22,3,5);
            Box(Iron,X-440,650+S*132,-42,14,3,12);
            Box(Amber,X+296,650+S*134,-53,4,14,8);
            Box(Black,X+282,650+S*143,-87,24,8,12);
        }
        Box(Iron,X+302,650,-81,12,282,14);
        for(int Y=550;Y<=750;Y+=40)
            Box(Zinc,X+309,Y,-81,2,18,3);
    }
    // Shore marker, cable reels and landing lights are cosmetic and not new cover.
    for(int X:{-11900,-11100,-9750}){
        Box(Iron,X,-935,25,12,12,250);
        Box(Lamp,X,-935,152,25,25,13);
    }
}
}
