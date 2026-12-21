#pragma once
#include "Foundry.h"
#include "IndustrialKit.h"
#include "../Public/MGBellHouseRules.h"

// One static instance batch for the opening, one for each moving part.
// The cubes in the mission still own all physical collision and traces.
namespace BellArt {
using namespace Foundry;

template<class B> void Slab(B& Box,const Opening::Block& Base,int Z){
    Box(Iron,Base.X,Base.Y,Z-Base.H*.5-1,Base.W,Base.D,Base.H);
    const int W=Base.W/10,D=Base.D/5;
    for(int I=0;I<10;++I)for(int J=0;J<5;++J){
        Box((I*7+J*3)%11?Zinc:Stone,Base.X-Base.W/2+(I+.5)*W,
            Base.Y-Base.D/2+(J+.5)*D,Z-1,W-2,D-2,2);
    }
}

template<class B> void Bulkhead(B& Box,const Opening::Block& Part,int Floor){
    const int X=Part.X,Y=Part.Y,H=Part.H,W=Part.W,D=Part.D;
    const bool Wall=H>=380;
    if(Wall)Box(Stone,X,Y,Floor+H*.5,W,D,H);
    else Industrial::Emit(Box,Industrial::Baffle,X,Y,Floor+H*.5,W,D,H);
    Box(Black,X,Y,Floor+8,W+3,D+3,16);
    Box(Wall?Petrol:Zinc,X,Y,Floor+66,W+2,D+2,96);
    Box(Chalk,X,Y,Floor+116,W+3,D+3,5);
    if(Wall){
        Box(Iron,X,Y,Floor+H-15,W+4,D+4,30);
        if(H>500)Box(Petrol,X,Y,Floor+555,W+3,D+3,110);
        return;
    }
    Box(Zinc,X,Y,Floor+H-4,W+2,D+2,8);
    for(int Side:{-1,1}){
        Box(Amber,X+Side*(W/2-16),Y,Floor+H/2,10,D+5,H-16);
        Box(Linen,X,Y+Side*(D/2+2),Floor+H-30,46,3,20);
    }
}

template<class B> void Interior(B& Box){
    using namespace BellHouse;
    Slab(Box,{-6600,0,6000,2000,100},GroundZ);
    Slab(Box,GroundSlab,GroundZ);
    for(const auto& D:Decks)Slab(Box,D,LoftZ);
    for(const auto& P:Opening::Blocks)Bulkhead(Box,P,GroundZ);
    for(const auto& P:GroundWalls)Bulkhead(Box,P,GroundZ);
    for(const auto& P:LoftWalls)Bulkhead(Box,P,LoftZ);

    // Wall-backed conduit and fixtures within the existing perimeter,
    // above head level. No new cover, route or detection cue.
    for(int X:{-9100,-8050,-6550,-4350}){
        Industrial::Emit(Box,Industrial::Tray,X,974,230,160,8,28);
        Box(Lamp,X,967,230,120,4,8);
        Box(Zinc,X,974,250,160,10,7);
    }
    // One stripe runs to supplies. Paired marks run to both 02 doors.
    for(int X=-8560;X<=-6760;X+=120)
        Box(Amber,X,1440,GroundZ+.6,102,11,1);
    for(int X:{-8500,Car.X})
        for(int Y=720;Y<1440;Y+=120)Box(Amber,X,Y,GroundZ+.6,11,100,1);
    for(int Side:{-1,1}){
        for(int X=-5780;X<-4720;X+=125){
            Box(Chalk,X,CardGate.Y+Side*29,LoftZ+.6,95,9,1);
            if(X>-5500)Box(Chalk,X,Side*29,GroundZ+.6,95,9,1);
        }
        for(int I=0;I<6;++I)Box(Amber,-6760-I*165,2910+Side*12,LoftZ+.6,125,7,1);
        // Rails and gauge marks are visible from either landing.
        Box(Iron,Car.X+Side*295,Car.Y,340,9,19,880);
        for(int Z=20;Z<760;Z+=125)Box(Chalk,Car.X+Side*292,Car.Y,Z,8,84,13);
    }
    for(int X:{SecurityX,TransferX}){
        for(int I=0;I<StairCount;++I){
            const int Y=StairStart+I*Tread+Tread/2,Z=(I+1)*Riser;
            Box(Iron,X,Y,GroundZ+Z*.5,StairWidth,Tread,Z);
            Box(Zinc,X,Y,GroundZ+Z-.6,StairWidth-2,Tread-2,1.2);
            Box(I%5?Chalk:Amber,X,Y-Tread/2+3,GroundZ+Z+.5,StairWidth-4,5,1);
            if(I%5==0)for(int Side:{-1,1})
                Box(Lamp,X+Side*(StairWidth/2-3),Y,GroundZ+Z+42,4,26,8);
        }
    }
    // The clock hangs opposite the arriving car. Twelve ticks, unequal hands,
    // two conduits to the desk, and a lamp above the release.
    constexpr int CX=-6800,CY=3550,CZ=LoftZ+195;
    Box(Iron,CX,CY,CZ,275,48,275);
    Box(Petrol,CX,CY-26,CZ,254,8,254);
    for(int I=0;I<12;++I){
        const double A=I*.5235987755982988;
        Box(I%3?Chalk:Lamp,CX+100*std::sin(A),CY-32,CZ+100*std::cos(A),
            I%3?6:12,6,I%3?14:23,-I*30);
    }
    Box(Amber,CX+32,CY-39,CZ-3,69,6,10,-5);
    Box(Chalk,CX+39,CY-45,CZ+22,93,6,7,30);
    Box(Black,CX,CY-49,CZ,19,6,19);
    for(int Z:{700,724})Box(Zinc,-7460,3555,Z,1020,16,12);
    Box(Iron,Desk.X,Desk.Y,LoftZ+274,196,60,24);
    Box(Lamp,Desk.X,Desk.Y,LoftZ+259,159,41,5);
    for(int Side:{-1,1}){
        Box(Iron,Desk.X+Side*90,Desk.Y,LoftZ+138,12,12,274);
        // Suspended boards above the approaches, clear of the player capsule.
        for(int X:{-8500,Car.X,SecurityX,TransferX})
            Box(Black,X+Side*135,977,242,7,7,58);
    }
}

template<class B> void CarDeck(B& Box){
    Box(Black,0,0,0,600,600,40);
    for(int I=-2;I<=2;++I)Box(Zinc,116*I,0,19,112,580,3);
    for(int S:{-1,1}){
        Box(Amber,0,S*215,21,490,11,1);
        Box(Amber,S*244,0,21,11,440,1);
        for(int X=-250;X<=250;X+=50)Box(Amber,X,S*269,21,16,48,1,0,0,S*33);
    }
}

template<class B> void Shutter(B& Box,double W,double D,double H){
    const bool Cross=W>D;
    Box(Black,0,0,0,W,D,H);
    for(double Z=-H*.5+14;Z<H*.5-5;Z+=28)
        Industrial::Emit(Box,Industrial::Fold,0,0,Z,W+(Cross?0:5),D+(Cross?5:0),24);
    for(int S:{-1,1}){
        Box(Amber,Cross?S*(W*.5-20):0,Cross?0:S*(D*.5-20),0,
            Cross?18:W+8,Cross?D+8:18,H);
        Box(Zinc,0,0,S*H*.34,W+6,D+6,14);
    }
}
}
