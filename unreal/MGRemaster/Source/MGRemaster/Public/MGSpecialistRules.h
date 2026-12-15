#pragma once
#include <algorithm>
#include "MGInventoryRules.h"
namespace Specialist {
struct Point{int X,Y;};
// Remake-authored preparation area, not historical room coordinates.
inline constexpr Point Cache{17300,-650},Reserve{17580,-650},Practice{17500,835};
constexpr bool InStore(double x,double y,double z){return x>16730&&x<17770&&y>-960&&y<960&&z>-110&&z<110;}
constexpr int Capacity(unsigned rank){return 4+int(std::clamp(rank,1u,4u))-1;}
struct Stock{bool Owned=false;int Rounds=0;};
constexpr Stock Restore(bool unlocked,bool owned,int rounds,unsigned rank){
    return {unlocked&&owned,unlocked&&owned?std::clamp(rounds,0,Capacity(rank)):0};
}
constexpr bool Eligible(bool unlocked,bool owned,bool equipped,bool live,bool contact,bool clear,int rounds){
    return unlocked&&owned&&equipped&&live&&contact&&clear&&rounds>0;
}
template<class Save> InventoryRules::AwardResult Spend(int& rounds,bool eligible,Save save){
    if(!eligible||rounds<=0)return InventoryRules::AwardResult::Rejected;
    return InventoryRules::DurableAward(rounds,[&]{--rounds;return true;},save);
}
}
