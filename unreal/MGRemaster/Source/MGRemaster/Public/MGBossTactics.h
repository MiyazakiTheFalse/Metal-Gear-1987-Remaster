#pragma once
#include <algorithm>
#include <cmath>

// Engine-neutral decisions, deliberately separate from damage, pathfinding,
// world state and animation. All positions are authored game-space nodes.
namespace BossTactics {
// Presentation only: one observed introduction per spawned encounter.
// Never changes an attack clock, grants invulnerability, or survives a reload.
struct Recognition {
    bool Seen=false;
    float Left=0.f;
    bool Step(float dt,bool engaged,bool observed,bool alive){
        if(!engaged||!alive){Left=0.f;return false;}
        if(!std::isfinite(dt)||dt<=0.f)return false;
        if(!Seen&&observed){Seen=true;Left=2.5f;return true;}
        Left=std::max(0.f,Left-dt);return false;
    }
    bool Active()const{return Left>0.f;}
    void Finish(){Left=0.f;}
};
constexpr unsigned Remaining(unsigned progress,unsigned goals){return progress<goals?goals-progress:0u;}
enum class Attack { Precision, Area };
struct Plan { Attack Style; float Warning, Radius, Damage; };
constexpr Plan Precision(float warning){return {Attack::Precision,warning,110.f,22.f};}
constexpr Plan Area(float warning){return {Attack::Area,warning+0.55f,150.f,18.f};}
struct Policy {
    unsigned Misses=0;
    Attack Previous=Attack::Precision;
    Plan Select(float warning) const {
        // After two successful evasions, change the next challenge. Never
        // repeat the larger attack; never shorten the warning to punish skill.
        return Misses>=2&&Previous!=Attack::Area?Area(warning):Precision(warning);
    }
    void Record(Attack style,bool connected){
        Previous=style;
        Misses=connected?0u:std::min(Misses+1u,2u);
    }
};
constexpr float SearchDelay=.75f, MemoryLimit=4.f;
struct Memory {
    float Age=0.f;
    bool Known=false, SearchUsed=false;
    void Reset(){Age=0;Known=false;SearchUsed=false;}
    void Observe(){Age=0;Known=true;SearchUsed=false;}
    void Lose(float dt){
        if(!Known||!std::isfinite(dt)||dt<=0)return;
        Age+=dt;
        if(Age>=MemoryLimit)Reset();
    }
    bool CanSearch()const{return Known&&!SearchUsed&&Age>=SearchDelay;}
    bool BeginSearch(){if(!CanSearch())return false;SearchUsed=true;return true;}
};
// LOS to remembered evidence only. Prefer a new angle, not the player's
// concealed position. Stable ties preserve deterministic replay.
inline float NodeScore(bool clear,float distance,bool alternate){
    return (clear?500.f:0.f)+(alternate?100.f:0.f)-distance*.15f;
}
constexpr bool CanStrike(bool clear,double delta,float radius){
    return clear&&delta>=0.&&delta<=radius;
}
}
