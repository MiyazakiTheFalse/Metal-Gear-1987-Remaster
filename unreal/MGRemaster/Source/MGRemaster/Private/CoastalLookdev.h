#pragma once
#include "Foundry.h"
#include "../Public/MGExteriorRules.h"

// Presentation-only parameters. Actual route, water footprint, actors and
// guard perception remain owned by Exterior and the existing mission.
namespace CoastalLookdev {
struct Surface {float Roughness,Metallic,Variation,Flow,Emission;};
constexpr Surface Material(Foundry::Finish F){
    using namespace Foundry;
    switch(F){
        case Water:return {.19f,0.f,.13f,.065f,0.f};
        case Stone:return {.79f,0.f,.18f,0.f,0.f};
        case Iron:return {.42f,.72f,.12f,0.f,0.f};
        case Zinc:return {.34f,.82f,.10f,0.f,0.f};
        case Rust:return {.76f,.25f,.19f,0.f,0.f};
        case Olive:case Moss:return {.66f,.12f,.14f,0.f,0.f};
        case Visor:return {.22f,.08f,.05f,0.f,0.f};
        case Lamp:return {.46f,0.f,0.f,0.f,3.f};
        case Chalk:case Amber:return {.73f,0.f,.06f,0.f,0.f};
        case Black:return {.80f,.03f,.08f,0.f,0.f};
        default:return {.69f,0.f,.10f,0.f,0.f};
    }
}
struct Light{int X,Y,Z;unsigned Color;int Lumens,Radius,SourceRadius;bool Shadow;};
// Five steady practical/fill sources; at most two shadow-casting lights.
// The entry and exit remain visible; warm loading pools orient the player.
inline constexpr Light Lights[]={
    {-11800,0,310,0x98b9d1,4300,1050,85,false},
    {-10700,-400,360,0x8aaabd,4800,1150,110,false},
    {-11450,475,174,0xffc481,2850,650,22,true},
    {-10050,475,174,0xffc481,2850,650,22,true},
    {-9700,0,290,0xb7d6d4,5100,900,55,false}
};
constexpr unsigned ShadowCount(){unsigned n=0;for(auto l:Lights)n+=l.Shadow?1u:0u;return n;}
static_assert(ShadowCount()==2);
// Same footprint as the real water rule. Only the visual surface is animated.
inline constexpr Exterior::Block WaterFootprint{-10350,-400,1300,1000,2};
static_assert(Exterior::InWater(WaterFootprint.X,WaterFootprint.Y));
}
