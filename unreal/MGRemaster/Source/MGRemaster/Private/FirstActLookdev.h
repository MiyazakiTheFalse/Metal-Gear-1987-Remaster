#pragma once
#include "B1Lookdev.h"
#include "../Public/MGAnnexRules.h"

// Material and light presentation only. No perception, progression, geometry
// or encounter timing changes. All finish values use the existing shader.
namespace FirstActLookdev {
enum class Sector{None,Prison,Tideworks,Security};
using Surface=CoastalLookdev::Surface;
using Light=CoastalLookdev::Light;
constexpr Surface Material(Sector S,Foundry::Finish F){
    using namespace Foundry;
    auto P=B1Lookdev::Material(F);
    if(S==Sector::Prison){
        if(F==Stone)P={.91f,0.f,.18f,0.f,0.f};
        if(F==Iron)P={.61f,.53f,.16f,0.f,0.f};
        if(F==Petrol)P={.75f,.10f,.13f,0.f,0.f};
        if(F==Linen||F==Chalk)P={.88f,0.f,.07f,0.f,0.f};
        if(F==Lamp)P.Emission=1.7f;
    }else if(S==Sector::Tideworks){
        if(F==Iron)P={.49f,.72f,.16f,0.f,0.f};
        if(F==Zinc)P={.37f,.78f,.10f,0.f,0.f};
        if(F==Rust)P={.82f,.20f,.19f,0.f,0.f};
        if(F==Petrol)P={.51f,.15f,.14f,0.f,0.f};
        if(F==Visor)P={.42f,.10f,.05f,0.f,0.f};
    }else if(S==Sector::Security){
        if(F==Stone)P={.82f,0.f,.10f,0.f,0.f};
        if(F==Iron)P={.38f,.75f,.08f,0.f,0.f};
        if(F==Zinc)P={.44f,.70f,.06f,0.f,0.f};
        if(F==Olive)P={.65f,.09f,.09f,0.f,0.f};
        if(F==Lamp)P.Emission=2.8f;
    }
    return P;
}
struct LightTuning{int Power,Radius,SourceRadius;bool Shadow;};
constexpr LightTuning Tune(Sector S,int Power,int Radius,bool Shadow){
    // Preserve the authored pools and their route colour; no new hazard cone.
    if(S==Sector::Prison)return {Power*9/10,Radius,30,Shadow};
    if(S==Sector::Tideworks)return {Power*9/10,Radius,38,Shadow};
    return {Power,Radius,24,Shadow};
}
inline constexpr Light SecurityLights[]={
    {5900,0,215,0xaacbd7,4800,850,55,false},
    {6300,-470,215,0xffcb91,4100,650,30,false},
    {7100,0,240,0xb9d2dc,4700,760,42,true},
    {7850,0,245,0xc5dce4,5900,900,50,false},
    {8300,0,230,0xa1becd,4500,720,42,true},
    {8750,-450,215,0xf0d3a5,3900,650,35,false},
    {9160,200,215,0xc9d6d0,4200,760,45,false},
    {9750,-550,215,0xe9ca99,4300,710,35,false},
    {10300,-560,215,0xb8d0d6,4500,730,50,false},
    {11000,-500,215,0xc6d9d9,4400,780,50,false}
};
constexpr unsigned SecurityShadows(){unsigned N=0;for(auto L:SecurityLights)N+=L.Shadow?1:0;return N;}
static_assert(SecurityShadows()==2);
// Already-existing exit light only points to an earned narrative transition.
// Explicit rescue gate prevents a stale visual timer implying progress.
constexpr float ExitLight(bool rescued,bool breached,float fade){
    return breached?180.f:!rescued?0.f:std::clamp(fade,0.f,1.f)*1250.f;
}
constexpr float CrewLight(bool connected){return connected?1600.f:0.f;}
}
