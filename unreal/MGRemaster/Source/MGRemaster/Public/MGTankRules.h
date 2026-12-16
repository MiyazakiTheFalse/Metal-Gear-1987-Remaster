#pragma once
#include <algorithm>
#include <cmath>
namespace TankGame {
// Abstract game-space vehicle course and collectible game-mine tokens.
// No real-world vehicle or explosive simulation.
inline constexpr int Start=29600,End=32800,Half=1000;
inline constexpr float Near=30300.f,Far=32000.f,Middle=31150.f;
inline constexpr unsigned Goals=3,Capacity=4;
constexpr float LaneY(unsigned lane){return -480.f+480.f*float(lane%3);}
constexpr bool InArena(double x,double y,double z){return x>Start&&x<End&&y>-Half&&y<Half&&z>-110&&z<110;}
constexpr bool Engage(double x,double y,double z){return InArena(x,y,z)&&x>30000&&x<32450;}
constexpr unsigned RestoreProgress(bool landed,bool owned,unsigned raw){return landed&&owned?std::min(raw,Goals):0u;}
constexpr int RestoreStock(bool landed,bool owned,int raw){return landed&&owned?std::clamp(raw,0,int(Capacity)):0;}
enum class Phase{Observe,Warn,Pass,Recover,Shift};
struct Event{bool warning=false,pass=false,mid=false,recover=false;};
struct Cycle {
    Phase At=Phase::Observe;
    float X=Near,Y=LaneY(0),Left=0;
    unsigned Lane=0,NextLane=0;
    bool East=true,Mid=false;
    Event Step(float dt,bool engaged,unsigned progress){
        Event e;
        if(!std::isfinite(dt)||dt<=0||progress>=Goals)return e;
        if(!engaged){
            // Park without teleportation. Resume any incomplete shift; a pass
            // interrupted by retreat must announce itself again on re-entry.
            if(At==Phase::Warn||At==Phase::Pass){At=Phase::Observe;Left=0;}
            return e;
        }
        dt=std::min(dt,.1f);
        switch(At){
        case Phase::Observe:At=Phase::Warn;Left=2.2f-.15f*float(progress);e.warning=true;break;
        case Phase::Warn:
            if((Left-=dt)<=0){At=Phase::Pass;e.pass=true;}break;
        case Phase::Pass:{
            const float old=X,goal=East?Far:Near;
            const float travel=(480.f+60.f*float(progress))*dt;
            X=East?std::min(goal,X+travel):std::max(goal,X-travel);
            if(!Mid&&((old<=Middle&&X>=Middle)||(old>=Middle&&X<=Middle))){Mid=true;e.mid=true;}
            if(X==goal){At=Phase::Recover;Left=2.1f+.3f*float(progress);e.recover=true;}
            break;}
        case Phase::Recover:
            if((Left-=dt)<=0){NextLane=(Lane+1)%3;At=Phase::Shift;}break;
        case Phase::Shift:{
            const float target=LaneY(NextLane),step=440.f*dt;
            Y=Y<target?std::min(target,Y+step):std::max(target,Y-step);
            if(Y==target){Lane=NextLane;East=!East;Mid=false;At=Phase::Observe;}
            break;}
        }
        return e;
    }
};
constexpr bool CanArm(bool engaged,bool selected,int stock,bool inReach,Phase phase){
    return engaged&&selected&&stock>0&&inReach&&phase!=Phase::Pass;
}
constexpr bool Contact(bool pass,bool sameLevel,double px,double py,double oldX,double newX,double laneY){
    const double lo=oldX<newX?oldX:newX,hi=oldX<newX?newX:oldX;
    return pass&&sameLevel&&px>=lo-175&&px<=hi+175&&py>=laneY-120&&py<=laneY+120;
}
template<class Save> bool Credit(unsigned& progress,int& stock,bool valid,Save save){
    if(!valid||progress>=Goals||stock<=0)return false;
    const auto oldProgress=progress;const int oldStock=stock;
    ++progress;--stock;
    if(save())return true;
    progress=oldProgress;stock=oldStock;return false;
}
}
