#pragma once
#include "Foundry.h"
#include "../Public/MGB2DrainageRules.h"

// World coordinates for floors. The same instanced box batches as the yard.
// No art primitive has collision. Rails and scale stripes sit on the walk surface.
namespace B2WorksArt {
template<class Batch> void Deck(Batch& b,bool roof){
    using namespace Foundry;
    using namespace B2Drain;
    const auto f=roof?RoofFloor:GroundFloor;
    const int z=(roof?Rise:0)-100;
    b(roof?Stone:Iron,f.X,0,z-50,f.W,f.D,100);
    for(int x=f.X-f.W/2+100;x<f.X+f.W/2;x+=200){
        b(roof?Zinc:Black,x,0,z+1,4,1900,1);
        for(int s:{-1,1})b(Chalk,x,s*885,z+1,180,10,2);
    }
    const auto button=Departure(roof), landing=Landing(roof);
    const int side=roof?-1:1;
    for(int s:{-1,1}){
        b(Petrol,button.X+s*154,button.Y-100*side,z+1,18,350,2);
        b(Chalk,landing.X+s*140,landing.Y,z+1,18,220,2);
    }
    b(Amber,button.X,button.Y-264*side,z+1,308,12,2);
    if(roof){
        for(int s:{-1,1}){
            b(Petrol,39500,s*610,z+2,1670,44,2);
            b(Petrol,38680,s*305,z+2,44,610,2);
            b(Petrol,40320,s*305,z+2,44,610,2);
            for(int x=38800;x<=40300;x+=250)b(Chalk,x,s*610,z+4,50,38,2);
        }
        b(Petrol,40660,0,z+2,680,44,2);
        return;
    }
    // Drain grilles, paired tread marks, a striped weigh plate and numbered bays.
    for(int x=34500;x<37700;x+=50)b(Zinc,x,-590,z+2,21,530,2);
    for(int s:{-1,1}){
        b(Rust,36100,s*110,z+2,2350,58,2);
        for(int x=35000;x<37200;x+=45)b(Black,x,s*110,z+3,15,52,1);
        b(Amber,West+s*214,0,z+4,14,388,2);
    }
    for(int i=0;i<3;++i){
        int x=West+i*900;
        b(Petrol,x,530,z+2,580,620,3);
        for(int j=0;j<=i;++j)b(Chalk,x+(j*2-i)*48,350,z+4,25,132,2);
    }
}
template<class Batch> void Machine(Batch& b){
    using namespace Foundry;
    // Relative to the centre of a 400 x 340 x 240 cm collision proxy.
    b(Iron,0,0,-34,320,236,86);
    b(Amber,35,0,12,284,224,66);
    b(Black,72,0,73,136,166,84);
    b(Petrol,72,0,78,140,168,58);
    b(Amber,72,0,113,161,191,14);
    b(Iron,-63,68,74,24,24,96);
    for(int s:{-1,1}){
        b(Black,10,s*134,-75,336,68,86);
        for(int x=-138;x<=160;x+=32)b(Zinc,x,s*165,-75,14,8,78);
        b(Amber,-95,s*94,-32,171,28,24,15);
        b(Lamp,-110,s*85,23,10,32,18);
        b(Iron,93,s*84,77,13,8,75);
        b(Rust,184,s*86,-8,20,36,48);
    }
    for(int i=0;i<7;++i)b(Black,-111,-54+i*18,-12,6,9,40);
}
template<class Batch> void Blade(Batch& b){
    using namespace Foundry;
    b(Zinc,0,0,0,27,338,98);
    b(Black,-10,0,-45,16,340,12);
    for(int y=-138;y<=138;y+=46)b(Amber,-15,y,32,5,22,23,0,23);
}
}
