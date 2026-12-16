#pragma once
namespace HindRules {
inline constexpr double Radius=255.;
constexpr bool InArena(double x,double y,double z){return x>19900&&x<21470&&y>-960&&y<960&&z>-110&&z<110;}
constexpr bool InZone(double dx,double dy){return dx*dx+dy*dy<=Radius*Radius;}
constexpr bool Strike(bool engaged,bool visible,double dx,double dy){return engaged&&visible&&InZone(dx,dy);}
constexpr bool Counter(bool engaged,bool visible,bool recovery,bool credited){return engaged&&visible&&recovery&&!credited;}
template<class State,class Credit,class Save>
bool DurableCredit(State& state,Credit credit,Save save){
    const State before=state;
    if(!credit()){state=before;return false;}
    if(!save(state.Done())){state=before;return false;}
    return true;
}
}
