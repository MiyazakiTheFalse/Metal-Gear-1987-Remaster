#pragma once
#include "MGB2DrainageRules.h"
#include <algorithm>
#include <cmath>
namespace EscapeRehearsal {
using B2Drain::Point;
inline constexpr int Start=73000;
inline constexpr Point StartStation{73400,-650},Anchor{73400,0},North{75200,700},South{75200,-700},Finish{78200,0};
inline constexpr double Budget=100.,SlowSpeed=85.,ConservativeRoute=6500.;
static_assert(ConservativeRoute/SlowSpeed<Budget);
enum Bit:unsigned{Ready=1,Completed=2};
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr bool Local(double x,double y,double z){return x>=Start&&B2Drain::Second(x,y,z);}
constexpr unsigned Restore(unsigned s,bool admitted,unsigned works){
    return admitted&&B2Drain::Has(works,B2Drain::Card)&&B2Drain::Has(works,B2Drain::Six)&&!(s&~3u)&&Has(s,Ready)?s:0;
}
enum class State {Idle,Running,Expired,Abandoned,Finished};
enum class Pressure{None,Normal,Urgent,Critical};
struct Result{
    bool Available=false;
    unsigned Routes=0;
    double Elapsed=0.,Remaining=0.;
};
struct Run{
    State At=State::Idle;
    unsigned Routes=0;
    double Left=Budget;
    bool Paused=false;
    bool Begin(bool local,bool ready){
        if(!local||!ready||At==State::Running)return false;
        *this=Run{};At=State::Running;return true;
    }
    void Step(double dt,bool local,bool paused){
        if(At!=State::Running)return;
        if(!local){At=State::Abandoned;Paused=false;return;}
        Paused=paused;
        if(paused||!std::isfinite(dt)||dt<=0.)return;
        Left=std::max(0.,Left-dt);
        if(Left<=1.e-8){Left=0.;At=State::Expired;}
    }
    bool Mark(unsigned side,bool local){
        if(At!=State::Running||!local||side>=2)return false;
        Routes|=1u<<side;return true;
    }
    bool CanFinish(bool local)const{return At==State::Running&&local&&Routes!=0&&Left>0.;}
    Pressure ReadPressure()const{
        if(At!=State::Running)return Pressure::None;
        return Left<=10.?Pressure::Critical:Left<=30.?Pressure::Urgent:Pressure::Normal;
    }
    Result ReadResult()const{
        if(At!=State::Finished)return {};
        return {true,Routes&3u,Budget-Left,Left};
    }
    // Only the successful owning checkpoint call site may request this.
    bool CommitFinish(){if(!CanFinish(true))return false;At=State::Finished;Paused=false;return true;}
};
}
