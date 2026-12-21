#pragma once
#include "Foundry.h"

// Visuals in local centimetres. The unit faces +X. Keep both feet on the
// floor and the shot query upright, even during the exposed exchange.
namespace EncounterArt {
template<class Batch> void Unit(Batch& b){
    using namespace Foundry;
    for(int side:{-1,1}){
        b(Black,0,side*25,-113,88,40,14);
        b(Iron,-6,side*25,-73,45,31,69);
        b(Zinc,16,side*25,-70,7,26,47);
        b(Black,-4,side*25,-35,39,28,14);
        b(Iron,-2,side*41,42,68,18,85);
        b(Zinc,3,side*41,81,74,18,12);
        for(int z:{35,46,57})b(Black,33,side*41,z,5,13,5);
    }
    b(Black,-8,0,25,65,66,110);
    b(Iron,-45,0,41,10,53,73);
    b(Iron,25,0,35,24,62,96);
    b(Zinc,0,0,92,39,37,20);
    b(Iron,9,0,107,54,58,26);
    b(Black,37,0,107,4,48,9);
    // A ribbed insert is exposed only when this unit's plate drops.
    b(Black,39,0,55,7,54,44);
    for(int z:{42,55,68})b(Chalk,43,0,z,2,40,6);
}
constexpr int PlateZ(bool open){return open?3:55;}
template<class Batch> void SurveyFrame(Batch& b){
    using namespace Foundry;
    // Open, unlit gantry with a broken aerial. Never a solid cover slab.
    for(int s:{-1,1}){
        b(Iron,0,s*53,-183,62,34,14);
        b(Zinc,0,s*53,-40,12,12,276);
        for(int z:{-137,-111})b(Rust,0,s*53,z,14,14,8);
    }
    b(Iron,0,0,98,22,150,18);
    b(Zinc,0,0,146,10,10,88);
    b(Black,0,-29,149,7,54,7);
    b(Rust,0,21,131,7,43,6);
}
}
