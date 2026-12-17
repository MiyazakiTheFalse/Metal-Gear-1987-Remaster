#pragma once
#include "Foundry.h"
#include "CoastalLookdev.h"
#include "../Public/MGExteriorRules.h"
#include <cmath>
namespace ExteriorArt {
using namespace Foundry;
template<class B> void Dress(B& Box){
    Box(Stone,-10850,0,-150,2500,2000,100);
    const auto Wet=CoastalLookdev::WaterFootprint;
    Box(Water,Wet.X,Wet.Y,-97,Wet.W,Wet.D,Wet.H);
    // Shoreline edging is flush to the walk plane; no fake depth or raised cover.
    for(int X=-10900;X<-9700;X+=100){
        Box(Stone,X,102,-99,92,5,1);
        Box(Iron,X,-902,-99,91,5,1);
    }
    for(int Y=-850;Y<100;Y+=100)Box(Stone,-11002,Y,-99,5,92,1);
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
        // Painted ribbed cargo roofs, bounded within their existing shape.
        for(int A=-240;A<=240;A+=80)
            Box(Zinc,X+A,650,155,9,292,5);
        // Loading lamp and bracket above the actual south cargo edge.
        Box(Iron,X,492,154,42,12,14);
        Box(Lamp,X,484,154,30,5,9);
        // Lower cab grille and divided windshield; no new collider.
        for(int I=-4;I<=4;++I)Box(Iron,X-486,650+I*20,-22,5,13,18);
        Box(Black,X-486,650,42,4,5,43);
        for(int A=-240;A<=240;A+=60)
            Box(Chalk,X+A,650,-99,2,238,1);
    }
    for(int X=-12000;X<-9700;X+=180){
        Box(Amber,X,365,-98,105,9,2);
        Box(Chalk,X,-940,-98,95,7,2);
    }
    // Shore marker, cable reels and landing lights are cosmetic and not new cover.
    for(int X:{-11900,-11100,-9750}){
        Box(Iron,X,-935,25,12,12,250);
        Box(Lamp,X,-935,152,25,25,13);
    }
}
}
