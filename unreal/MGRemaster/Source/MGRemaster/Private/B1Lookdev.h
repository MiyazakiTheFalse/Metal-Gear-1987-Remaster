#pragma once
#include "CoastalLookdev.h"
#include "../Public/MGBellHouseRules.h"

// Original industrial lookdev. Reuse the existing PBR shader, not coastal
// colour or water animation. Gameplay geometry and interlocks own all cues.
namespace B1Lookdev {
using Surface=CoastalLookdev::Surface;
using Light=CoastalLookdev::Light;
constexpr Surface Material(Foundry::Finish F){
    using namespace Foundry;
    switch(F){
        case Stone:return {.86f,0.f,.14f,0.f,0.f};
        case Iron:return {.48f,.68f,.12f,0.f,0.f};
        case Zinc:return {.47f,.72f,.08f,0.f,0.f};
        case Petrol:return {.62f,.18f,.08f,0.f,0.f};
        case Black:return {.80f,.04f,.07f,0.f,0.f};
        case Lamp:return {.5f,0.f,0.f,0.f,2.5f};
        case Amber:case Chalk:return {.81f,0.f,.04f,0.f,0.f};
        default:return {.73f,.05f,.10f,0.f,0.f};
    }
}
// Along the yard/security/transfer route. Local pools replace ten uniform
// fills. Two shadow sources maximum in this route, no strobe or patrol cone.
inline constexpr Light Yard[]={
    {-9300,0,260,0xa9c7d2,4900,950,70,false},
    {-8600,-420,245,0xc1d5df,4400,790,55,false},
    {-8050,430,255,0xffd2a0,4100,780,35,true},
    {-7280,0,260,0xc7d9df,4700,900,65,false},
    {-6550,0,260,0xd0dfd7,5200,950,65,false},
    {-5860,-400,245,0xb3cdd1,4300,810,50,false},
    {-5260,0,260,0xd0ded7,4800,850,35,true},
    {-4350,0,260,0xe6cfaa,5200,1000,65,false}
};
enum class Landing { Away, Moving, Board };
constexpr Landing ReadLanding(const BellHouse::Lift& L,bool top,bool ready){
    return !ready?Landing::Away:L.Moving?Landing::Moving:L.Open(top)?Landing::Board:Landing::Away;
}
constexpr unsigned LandingColour(Landing L){
    return L==Landing::Board?0x9bd5bc:L==Landing::Moving?0xe2b266:0x788b8c;
}
constexpr unsigned GasColour(bool isolated){return isolated?0xc3dce6:0xc5d082;}
}
