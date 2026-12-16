#pragma once
#include <array>
#include <cstddef>

namespace InventoryCheckpoint {
// Stable catalogue IDs, independent of the inventory's UI order.
// Ownership and progression remain validated by mission rules.
inline constexpr std::array<const char*,2> OpeningIds{"HANDGUN","RATION"};
inline constexpr std::array<const char*,6> FieldIds{
    "HANDGUN","RATION","CHAFF","SMG","GRENADE_LAUNCHER","MINE"};
enum Slot : std::size_t { Handgun, Ration, Chaff, Smg, Launcher, Mine };
using Opening = std::array<int,OpeningIds.size()>;
using Field = std::array<int,FieldIds.size()>;

// Reject the whole map on unknown/missing/negative entries. Never blend
// two generations of checkpoint stock; zero is a valid saved quantity.
template<std::size_t N,class Lookup>
bool Read(const std::array<const char*,N>& ids,std::size_t count,Lookup lookup,
          std::array<int,N>& out){
    if(count!=N)return false;
    std::array<int,N> staged{};
    for(std::size_t i=0;i<N;++i){
        const int* value=lookup(ids[i]);
        if(!value||*value<0)return false;
        staged[i]=*value;
    }
    out=staged;
    return true;
}
template<std::size_t N,class Lookup>
std::array<int,N> Resolve(const std::array<const char*,N>& ids,std::size_t count,
                          Lookup lookup,std::array<int,N> legacy){
    Read(ids,count,lookup,legacy);
    return legacy;
}
template<std::size_t N,class Emit>
void Write(const std::array<const char*,N>& ids,const std::array<int,N>& values,Emit emit){
    for(std::size_t i=0;i<N;++i)emit(ids[i],values[i]);
}
template<std::size_t N,class Lookup>
bool Matches(const std::array<const char*,N>& ids,std::size_t count,Lookup lookup,
             const std::array<int,N>& expected){
    std::array<int,N> actual{};
    return Read(ids,count,lookup,actual)&&actual==expected;
}
}
