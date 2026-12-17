#pragma once
#include <algorithm>
#include <cmath>
// Engine-neutral tuning shared by the existing character and encounter tests.
// Distances in cm, seconds in simulation time. No invulnerability.
namespace Combat {
constexpr float EvadeSeconds=.46f, EvadeCooldown=.85f, EvadeSpeed=700.f, EvadeAcceleration=4800.f;
constexpr float NormalAcceleration=1800.f, AimClearance=5.f;
// Keep authored boss credit unchanged; ordinary guards use differentiated stock costs.
constexpr float ShotDamage(bool smg,bool ordinaryGuard){return smg&&ordinaryGuard?60.f:100.f;}
struct Evade {
    float Active=0.f, Cooldown=0.f;
    bool Running()const{return Active>0.f;}
    bool Start(bool allowed){
        if(!allowed||Running()||Cooldown>0.f)return false;
        Active=EvadeSeconds;Cooldown=EvadeCooldown;return true;
    }
    bool Step(float dt){
        if(!std::isfinite(dt)||dt<=0.f)return false;
        const bool before=Running();
        Active=std::max(0.f,Active-dt);Cooldown=std::max(0.f,Cooldown-dt);
        return before&&!Running();
    }
    void Cancel(){Active=0.f;}
};
// Abstract proximity checks for game actors: reject other floors and invalid contacts.
constexpr bool MeleeContact(double distance,double height,double facing){
    return distance>=20.&&distance<165.&&height>-110.&&height<110.&&facing>=.58;
}
constexpr bool CanMelee(bool alive,bool grounded,bool cinematic,bool evading,bool codec,bool menu){
    return alive&&grounded&&!cinematic&&!evading&&!codec&&!menu;
}
constexpr bool Engaged(bool before,double x,double y){
    return y>-960. && y<960. && x>(before?6750.:6870.) && x<8480.;
}
constexpr bool MuzzleBlocked(bool cameraHit,bool muzzleHit,bool sameActor){
    return muzzleHit && (!cameraHit || !sameActor);
}
}
