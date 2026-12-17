#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>

// Presentation-only identity of actual visited spaces. No mission flags,
// camera movement, travel, audio, unlock or save transaction is owned here.
namespace LocationIdentity {
enum class Id : unsigned { None,Coast,Perimeter,Security,BellHouse,Prison,Tideworks,Annex,Utility,Roof,Courtyard,DesertOne,B2Receiving,B2Works,B2Roof,B2Basement,B2Second,DesertTwo,Flooded,Detention,Observation,Rehearsal,Count };
constexpr std::uint32_t Bit(Id id){
    const unsigned n=unsigned(id);
    return n>0&&n<unsigned(Id::Count)?std::uint32_t(1)<<n:0u;
}
static_assert(unsigned(Id::Count)<32);
struct Arrival{
    static constexpr float Dwell=.70f,Display=2.6f;
    Id Candidate=Id::None,Shown=Id::None;
    std::uint32_t Seen=0;
    float Stable=0.f,Left=0.f;
    bool Seeded=false;
    void Clear(){Shown=Id::None;Left=0.f;}
    void Step(float dt,Id local,bool quiet){
        if(!std::isfinite(dt)||dt<=0.f)return;
        dt=std::min(dt,.1f);
        if(!Seeded){
            // Current loaded location is the baseline, not a fresh arrival.
            if(!Bit(local))return;
            Seeded=true;Candidate=local;Seen|=Bit(local);return;
        }
        if(local!=Candidate){Candidate=local;Stable=0.f;Clear();}
        if(!quiet)Clear();
        if(Left>0.f){Left=std::max(0.f,Left-dt);if(Left<=0.f)Clear();}
        const auto bit=Bit(local);
        if(!bit||(Seen&bit))return;
        Stable+=dt;
        if(Stable+1.e-5f<Dwell)return;
        Seen|=bit;
        // A busy arrival is consumed, not queued to fire unexpectedly later.
        if(quiet){Shown=local;Left=Display;}
    }
};
}
