#pragma once
#include <algorithm>
#include <cmath>

// Presentation only: never changes movement, damage, detection or collision.
namespace SnakePerformance {
enum class Beat { Observe, Walk, Run, Aim, Cover, Peek, Crouch, Prone, Evade, Knock, Melee, Fire, Hurt, Radio, Change, Down, Breach, Rescue };
enum class Interaction { None, Breach, Rescue };
struct Input {
    Interaction Action=Interaction::None;
    float ActionPhase=0.f;
    float Speed=0, ViewYaw=0, Recoil=0, Hurt=0, Clock=0;
    bool Down=false, Evading=false, Prone=false, Cover=false, Crouch=false, Aim=false,
        Sprint=false, Peek=false, Knock=false, Melee=false, Radio=false, Change=false;
};
struct Pose { Beat State; float Lean, Bow, HeadYaw; };
inline Pose Resolve(const Input& in){
    const float motion=std::clamp(in.Speed/350.f,0.f,1.f);
    const bool moving=in.Speed>15.f;
    const float breath=.35f*std::sin(in.Clock*1.65f);
    Beat beat=Beat::Observe;
    float lean=3.f+4.f*motion, bow=-2.f, gaze=0.f;
    if(in.Prone){beat=Beat::Prone;lean=0;bow=0;}
    else if(in.Cover){beat=in.Peek?Beat::Peek:Beat::Cover;lean=in.Peek?6.f:2.f;bow=-2;}
    else if(in.Crouch){beat=Beat::Crouch;lean=12.f+3.f*motion;bow=-5.f;}
    else if(in.Aim){beat=Beat::Aim;lean=6.f;bow=-3.f;}
    else if(moving){beat=in.Sprint?Beat::Run:Beat::Walk;lean=in.Sprint?14.f:5.f+2.f*motion;bow=-.5f*lean;}
    if(!in.Prone&&!in.Aim&&!in.Evading&&!in.Melee)
        gaze=std::clamp(in.ViewYaw,-28.f,28.f);
    if(in.Radio&&!moving&&!in.Prone&&!in.Aim&&!in.Cover)beat=Beat::Radio;
    if(in.Change)beat=Beat::Change;
    if(in.Knock)beat=Beat::Knock;
    if(in.Melee){beat=Beat::Melee;lean+=4.f;}
    // Authored anticipation/contact/recovery envelope; movement and danger override.
    if(!moving&&!in.Prone&&!in.Cover&&!in.Aim&&!in.Change&&!in.Radio&&!in.Knock&&!in.Melee&&in.Action!=Interaction::None){
        const float t=std::clamp(in.ActionPhase,0.f,1.f);
        const float envelope=std::sin(t*3.14159265f);
        beat=in.Action==Interaction::Breach?Beat::Breach:Beat::Rescue;
        lean+=(in.Action==Interaction::Breach?12.f:7.f)*envelope;
        bow-=(in.Action==Interaction::Breach?4.f:12.f)*envelope;
        gaze=0.f;
    }
    if(in.Recoil>0){beat=Beat::Fire;lean-=3.f*std::clamp(in.Recoil,0.f,1.f);}
    if(in.Evading){beat=Beat::Evade;lean=18.f;bow=-8.f;gaze=0;}
    if(in.Hurt>0){beat=Beat::Hurt;lean+=6.f*std::clamp(in.Hurt,0.f,1.f);gaze=0;}
    if(in.Down){beat=Beat::Down;lean=0;bow=0;gaze=0;}
    // Prone geometry stays aligned: upper-body event layers are rig-authoring inputs.
    if(in.Prone){lean=0;bow=0;gaze=0;}
    return {beat,lean+(in.Prone||in.Down?0.f:breath),bow,gaze};
}
inline const char* Name(Beat beat){
    switch(beat){
    case Beat::Observe:return "Observe";case Beat::Walk:return "Walk";case Beat::Run:return "Run";
    case Beat::Aim:return "Aim";case Beat::Cover:return "Cover";case Beat::Peek:return "Peek";
    case Beat::Crouch:return "Crouch";case Beat::Prone:return "Prone";case Beat::Evade:return "Evade";
    case Beat::Knock:return "Knock";case Beat::Melee:return "Melee";case Beat::Fire:return "Fire";
    case Beat::Hurt:return "Hurt";case Beat::Radio:return "Radio";case Beat::Change:return "Change";
    case Beat::Down:return "Down";case Beat::Breach:return "Breach";case Beat::Rescue:return "Rescue";
    }
    return "Observe";
}
}
