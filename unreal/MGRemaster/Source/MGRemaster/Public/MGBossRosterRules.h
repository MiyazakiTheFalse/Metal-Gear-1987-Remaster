#pragma once
#include <algorithm>
#include <cmath>
#include "MGKidRules.h"

// Portable encounter decision core for future authored actors. Never reads
// hidden transforms, invents supplies, or spawns/teleports actors.
// Each adapter must translate cues to actual animation, collision and effects.
namespace BossRoster {
enum class Id { Mercenaries, MachinegunKid, HindD, Tank, Bulldozer, FireTrooper, BloodyBrad, CowardDuck, TX55, BigBoss };
enum class Phase { Observe, Telegraph, Active, Recover, Reposition, Complete };
enum class Action { None, Signal, Suppress, Pass, Advance, Compress, Heat, PairCommit, HostageFeint, SecuritySweep, Duel, ChangeLane, Rescue, Sabotage };
struct Spec { Action First, Later; float Warn, Active, Recover, Move; unsigned Goals, Actors; bool Optional, RequiresTool; };
constexpr Spec Get(Id id){
    switch(id){
    case Id::Mercenaries:return {Action::Signal,Action::ChangeLane,1.4f,.8f,2.6f,1.2f,4,4,true,false};
    case Id::MachinegunKid:return {Action::Suppress,Action::Suppress,1.35f,1.15f,2.6f,1.4f,4,1,false,false};
    case Id::HindD:return {Action::Pass,Action::Pass,1.8f,1.4f,2.8f,2.0f,4,1,false,true};
    case Id::Tank:return {Action::Advance,Action::Advance,1.7f,1.4f,2.8f,1.7f,3,1,false,true};
    case Id::Bulldozer:return {Action::Compress,Action::Compress,1.6f,1.0f,2.4f,1.4f,3,1,false,true};
    case Id::FireTrooper:return {Action::Heat,Action::Heat,1.55f,1.2f,2.8f,1.5f,4,1,false,false};
    case Id::BloodyBrad:return {Action::PairCommit,Action::PairCommit,1.65f,1.1f,2.8f,1.5f,4,2,false,true};
    case Id::CowardDuck:return {Action::HostageFeint,Action::HostageFeint,1.55f,.9f,3.0f,1.4f,3,1,false,false};
    case Id::TX55:return {Action::SecuritySweep,Action::SecuritySweep,1.8f,1.2f,3.2f,1.2f,0,1,false,true};
    case Id::BigBoss:return {Action::Duel,Action::ChangeLane,1.35f,1.0f,2.3f,1.4f,5,1,false,false};
    }
    return {Action::None,Action::None,0,0,0,0,0,0,false,false};
}
struct Input {
    bool Engaged=false, Observed=false, SafeRoute=false, ToolReady=false;
    bool HostagesSafe=false, ExposureClear=false, HazardClear=false;
    bool AllRequiredRescued=false, SourceSequenceVerified=false;
};
struct Cue { Action Kind=Action::None; unsigned Actor=0, Lane=0; Phase At=Phase::Observe; };
struct State {
    Id Kind;
    Phase Current=Phase::Observe;
    float Left=0;
    unsigned Progress=0, Actor=0, Lane=0, Cycle=0;
    unsigned DisabledMask=0;
    bool Credited=false, OptionalBypass=false;
    unsigned ActorCredits[4]={0,0,0,0};
    bool ValidSequence=false;
    unsigned SequenceLength=0;
    explicit State(Id id):Kind(id){}
    bool Done()const{return Current==Phase::Complete;}
    bool CanCommit(const Input& in)const{
        const auto s=Get(Kind);
        if((Kind==Id::CowardDuck&&Progress>=s.Goals)||!in.Engaged||!in.SafeRoute||(s.RequiresTool&&!in.ToolReady))return false;
        if(Kind==Id::TX55&&(!ValidSequence||!in.SourceSequenceVerified))return false;
        if(Kind==Id::CowardDuck&&!in.HostagesSafe)return false;
        // TX-55 is an environmental security cycle, not a sentient actor.
        return in.Observed||Kind==Id::TX55;
    }
    bool ConfigureSequence(unsigned n,bool verified){
        if(Kind!=Id::TX55||Current!=Phase::Observe||Progress||!verified||n==0||n>32)return false;
        SequenceLength=n;ValidSequence=true;return true;
    }
    void NextActor(){
        const unsigned n=Get(Kind).Actors;
        for(unsigned i=0;i<n;++i){Actor=(Actor+1)%n;if(!(DisabledMask&(1u<<Actor)))return;}
    }
    Cue Step(float dt,const Input& in){
        if(Done()||!std::isfinite(dt)||dt<=0)return {};
        auto s=Get(Kind);
        if(Kind==Id::MachinegunKid){const auto P=KidRules::For(Progress);s.Warn=P.Warn;s.Active=P.Active;s.Recover=P.Recover;s.Move=P.Move;}
        if(!in.Engaged){Current=Phase::Observe;Left=0;Credited=false;return {};}
        if(Current==Phase::Observe){
            if(!CanCommit(in))return {};
            Current=Phase::Telegraph;Left=s.Warn;Credited=false;
            return {Cycle?s.Later:s.First,Actor,Lane,Current};
        }
        if(Current==Phase::Active&&(!in.SafeRoute||(Kind==Id::CowardDuck&&!in.HostagesSafe))){Current=Phase::Recover;Left=s.Recover;return {};}
        Left=std::max(0.f,Left-dt);
        if(Left>0)return {};
        switch(Current){
        case Phase::Telegraph:
            // If visibility, safe escape, or required equipment is gone,
            // cancel the damaging phase, retain a readable recovery window.
            if(!CanCommit(in)){Current=Phase::Recover;Left=s.Recover;return {};}
            Current=Phase::Active;Left=s.Active;
            return {Cycle?s.Later:s.First,Actor,Lane,Current};
        case Phase::Active:Current=Phase::Recover;Left=s.Recover;return {};
        case Phase::Recover:
            Current=Phase::Reposition;Left=s.Move;
            // Distinct authored lane policies, not arbitrary pursuit of hidden transforms.
            switch(Kind){
            case Id::MachinegunKid:case Id::HindD:case Id::Tank:Lane=(Lane+1)%3;break;
            case Id::Bulldozer:Lane=0;break;
            case Id::FireTrooper:Lane=Lane==0?2:0;break;
            case Id::CowardDuck:Lane=Lane==1?2:1;break;
            case Id::TX55:Lane=(Lane+1)%3;break;
            default:Lane=(Lane+2)%3;break;
            }
            if(Kind==Id::Mercenaries||Kind==Id::BloodyBrad)NextActor();
            return {Action::ChangeLane,Actor,Lane,Current};
        case Phase::Reposition:
            ++Cycle;Current=Phase::Observe;return {};
        default:return {};
        }
    }
    // Actor adapters must verify actual contact, tool identity and visibility.
    // Generic hit credit is explicitly forbidden for TX55 and unsafe hostages.
    bool Credit(const Input& in,bool validContact,unsigned target=0){
        if(Done()||Current!=Phase::Recover||Credited||!validContact||
           !in.Engaged||!in.ExposureClear||Kind==Id::TX55)return false;
        if(Get(Kind).RequiresTool&&!in.ToolReady)return false;
        if(Kind==Id::FireTrooper&&!in.HazardClear)return false;
        if(Kind==Id::CowardDuck&&(!in.HostagesSafe||Progress>=Get(Kind).Goals))return false;
        if(Kind==Id::Mercenaries||Kind==Id::BloodyBrad){
            if(target!=Actor||(DisabledMask&(1u<<Actor)))return false;
            // Brad pair each take two alternating valid credits; no simultaneous attacks.
            if(++ActorCredits[Actor]>=(Kind==Id::Mercenaries?1u:2u))DisabledMask|=1u<<Actor;
        }
        Credited=true;++Progress;
        if(Progress>=Get(Kind).Goals){
            // Coward Duck victory is completed only after actual rescue.
            if(Kind!=Id::CowardDuck||in.AllRequiredRescued)Current=Phase::Complete;
        }
        return true;
    }
    bool Rescue(const Input& in){
        if(Kind!=Id::CowardDuck||Done()||Progress<Get(Kind).Goals||
           !in.Engaged||!in.HostagesSafe||!in.AllRequiredRescued)return false;
        Current=Phase::Complete;return true;
    }
    bool Bypass(bool alternateRouteReached){
        if(Kind!=Id::Mercenaries||Done()||!alternateRouteReached)return false;
        OptionalBypass=true;Current=Phase::Complete;return true;
    }
    bool Sabotage(const Input& in,unsigned index,bool validContact){
        if(Kind!=Id::TX55||Done()||!ValidSequence||!in.SourceSequenceVerified||
           Current!=Phase::Recover||Credited||!in.Engaged||!in.ToolReady||
           !in.ExposureClear||!validContact||index!=Progress)return false;
        Credited=true;
        if(++Progress==SequenceLength)Current=Phase::Complete;
        return true;
    }
};
}
