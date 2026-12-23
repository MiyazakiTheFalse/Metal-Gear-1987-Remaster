#pragma once
#include "IndustrialKit.h"
#include "Tideworks.h"

// Original pressed-metal kit. Dimensions in cm. State is supplied by the
// existing owners, never inferred from a material, count or mesh load.
namespace WorksArt {
using namespace Foundry;

// Thin and thick openings use the same local axes. The gallery actor rotates
// the entire assembly after dressing. Never scale height with the lift travel.
template<class B> void Shutter(B& box,double thickness,double span,double height){
    Industrial::Emit(box,Industrial::WorksLeaf,0,0,0,thickness,span,height);
    for(int i=-7;i<=7;++i)
        box(Zinc,0,0,i*height*25./380.,thickness+3,span-2,6);
    for(int s:{-1,1}){
        box(Amber,0,s*(span*.5-10),0,thickness+4,15,height);
        box(Black,0,s*(span*.5-20),0,thickness+3.5,3,height-4);
    }
}

// Keep the identifier on the building. The leaf can rise, be hidden or go
// away completely without taking a route name with it. Signs face both ways.
template<class B> void LaneSigns(B& box,const Tideworks::Rect& gate,int bars,Finish paint){
    for(int x:{2130,3060}){
        box(Black,x,gate.Y,185,18,213,73);
        box(Iron,x,gate.Y,250,12,18,64);
        for(int side:{-1,1})
            for(int i=0;i<bars;++i)
                box(paint,x+side*11,gate.Y+30*i-15*(bars-1),185,5,15,49);
    }
    for(int side:{-1,1}){
        const double x=gate.X+side*(gate.W*.5+19);
        box(Black,x,gate.Y,185,12,181,73);
        for(int s:{-1,1})box(Iron,x,gate.Y+s*68,250,8,9,64);
        for(int i=0;i<bars;++i)
            box(paint,x+side*8,gate.Y+30*i-15*(bars-1),185,5,15,49);
    }
}

template<class B> void Cabinet(B& box){
    Industrial::Emit(box,Industrial::CrewCabinet,0,0,0,110,180,196);
    for(int s:{-1,1}){
        box(Zinc,s*27,92,4,50,5,170);
        box(Black,s*14,96,10,5,4,24);
        for(int z:{-61,5,69})box(Iron,s*51,94,z,4,4,13);
        for(int j=0;j<4;++j){
            box(Black,s*27,94.8,-57+6*j,31,1.2,3);
            box(Iron,s*27,95.6,-55.7+6*j,32,2,1.6);
        }
    }
    // Empty cradle and crew label stay when the independent bundle is taken.
    box(Black,0,94.5,61,84,2,28);
    box(Iron,0,98,47,84,10,3);
    box(Linen,0,95.6,82,45,2.6,7);
    for(int i=0;i<5;++i)box(Black,-17+i*5,97,82,2,1,4);
    box(Petrol,10,97,82,16,1,2);
}

template<class B> void Bundle(B& box){
    // Local to the collectible, not the wardrobe. The front fold sits over
    // the seam. All pieces leave together on a committed collection.
    for(int s:{-1,1}){
        box(Navy,0,1.6,s*6,75,5.8,11.7);
        box(Denim,s*23,4.6,0,4,1.4,23.6);
    }
    box(Linen,0,5,0,30,1.6,8);
    box(Navy,0,6,0,19,.7,2);
}

// Permanent three-bar identity at each end of the rack, separate from the
// availability token. Both faces can be approached along the corridor.
template<class B> void RackBadge(B& box,const Tideworks::Rect& rack){
    for(int s:{-1,1}){
        const double y=rack.Y+s*rack.D*.5;
        box(Amber,rack.X-57,y+s*1.6,-45,39,3.6,44);
        for(int k=-1;k<=1;++k)box(Black,rack.X-57+k*10,y+s*3.6,-45,5,1.4,28);
        box(Black,rack.X+50,y+s*1.8,-43,22,4,30);
        box(Zinc,rack.X+50,y+s*4,-33,5,3,4);
    }
}

template<class B> void SpareTag(B& box){
    // Relative to the rack actor. Only this group uses the live predicate.
    for(int s:{-1,1}){
        const double y=s*(Tideworks::TagLocker.D*.5+4.6);
        box(Linen,50,y,-4,15,2,20);
        box(Amber,50,y+s*1.2,3,15,1,5);
        for(int k=-1;k<=1;++k)box(Black,50+k*4,y+s*1.2,-6,2,1,9);
    }
}
}
