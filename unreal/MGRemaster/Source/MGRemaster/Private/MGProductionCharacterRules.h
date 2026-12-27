#pragma once
#include <cstring>
#include <initializer_list>

// Presentation only: these choices never drive AI, collision or movement.
namespace MGProduction
{
inline constexpr const char* PlayerMeshes[]={"Default","Seized","Maintenance","Enemy","EnemySeized"};
inline constexpr const char* GuardMeshes[]={"Default"};
inline constexpr const char* PlayerClips[]={
    "Idle","Walk","Run","Aim","AimWalk","Crouch","CrouchWalk","CrouchAim","CrouchAimWalk",
    "Prone","ProneCrawl","ProneAim","ProneAimCrawl","Cover","CoverWalk","Peek","Knock",
    "Evade","Hit","Down","Melee","Recoil","Radio","Change"};
inline constexpr const char* GuardClips[]={
    "Idle","IdleWary","Walk","Run","Rest","Search","Radio","AttackWindup","Attack","Recover","Hit","Down"};
inline bool Is(const char* A,const char* B) {return std::strcmp(A,B)==0;}
inline bool Locomotion(const char* State) {
    for (const auto* Name:{"Walk","Run","AimWalk","CrouchWalk","CrouchAimWalk","ProneCrawl","ProneAimCrawl","CoverWalk"})
        if(Is(State,Name))return true;
    return false;
}
inline bool Loop(const char* State) {
    for (const auto* Name:{"Down","Hit","Melee","Recoil","Knock","Evade","Change","AttackWindup","Attack","Recover"})
        if(Is(State,Name))return false;
    return true;
}
inline const char* Variant(bool Maintenance,bool Enemy,bool Seized) {
    return Maintenance?"Maintenance":Enemy?(Seized?"EnemySeized":"Enemy"):(Seized?"Seized":"Default");
}
struct PlayerState {
    bool Down=false,Hurt=false,Evade=false,Melee=false,Recoil=false,Knock=false,Peek=false,
         Prone=false,Cover=false,Crouch=false,Aim=false,Moving=false,Running=false,Radio=false,Change=false;
};
inline const char* PlayerClip(const PlayerState& S) {
    if(S.Down)return "Down";
    if(S.Hurt)return "Hit";
    if(S.Evade)return "Evade";
    if(S.Melee)return "Melee";
    if(S.Recoil)return "Recoil";
    if(S.Knock)return "Knock";
    if(S.Peek)return "Peek";
    if(S.Prone)return S.Aim?(S.Moving?"ProneAimCrawl":"ProneAim"):(S.Moving?"ProneCrawl":"Prone");
    if(S.Cover)return S.Moving?"CoverWalk":"Cover";
    if(S.Crouch)return S.Aim?(S.Moving?"CrouchAimWalk":"CrouchAim"):(S.Moving?"CrouchWalk":"Crouch");
    if(S.Aim)return S.Moving?"AimWalk":"Aim";
    if(S.Moving)return S.Running?"Run":"Walk";
    if(S.Change)return "Change";
    if(S.Radio)return "Radio";
    return "Idle";
}
struct GuardState {
    bool Down=false,Hurt=false,Rest=false,Windup=false,Attack=false,Radio=false,
         Moving=false,Running=false,Recover=false,Search=false,Wary=false;
};
inline const char* GuardClip(const GuardState& S) {
    if(S.Down)return "Down";
    if(S.Hurt)return "Hit";
    if(S.Rest)return "Rest";
    if(S.Windup)return "AttackWindup";
    if(S.Attack)return "Attack";
    if(S.Radio)return "Radio";
    if(S.Moving)return S.Running?"Run":"Walk";
    if(S.Recover)return "Recover";
    if(S.Search)return "Search";
    if(S.Wary)return "IdleWary";
    return "Idle";
}
}
