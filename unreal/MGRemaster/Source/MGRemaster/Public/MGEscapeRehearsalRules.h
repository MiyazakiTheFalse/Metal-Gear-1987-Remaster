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
// Authored confrontation occupies the west vestibule; practice uses the existing route.
inline constexpr Point FinalReserve{73400,650},FinalOpponent{74150,0};
inline constexpr B2Drain::Rect FinalCover{73800,0,180,400};
inline constexpr unsigned FinalEntered=1,FinalGoals=3;
constexpr unsigned RestoreFinal(unsigned raw,bool campaign,bool disabled){
    return campaign&&disabled&&raw<=FinalEntered+FinalGoals?raw:0;
}
constexpr bool FinalWon(unsigned s){return s==FinalEntered+FinalGoals;}
constexpr bool FinalLocal(double x,double y,double z){return x>=73000&&x<74300&&B2Drain::Second(x,y,z);}
enum class FinalPhase{Observe,Warning,Pressure,Recover};
struct Confrontation{
    bool Active=false,Credited=false,PressureUsed=false;
    FinalPhase At=FinalPhase::Observe;
    double Left=1.5;
    bool Begin(unsigned state,bool local){if(!local||Active||state<FinalEntered||FinalWon(state))return false;*this=Confrontation{};Active=true;return true;}
    bool Step(double dt,bool local,bool visible){
        if(!local){*this=Confrontation{};return false;}
        if(!Active||!std::isfinite(dt)||dt<=0.)return false;
        Left-=std::min(dt,.1);
        if(Left<=1.e-8){
            switch(At){
            case FinalPhase::Observe:At=FinalPhase::Warning;Left=1.5;break;
            case FinalPhase::Warning:At=FinalPhase::Pressure;Left=.8;PressureUsed=false;break;
            case FinalPhase::Pressure:At=FinalPhase::Recover;Left=2.5;Credited=false;break;
            default:At=FinalPhase::Observe;Left=1.5;break;
            }
        }
        if(At==FinalPhase::Pressure&&visible&&!PressureUsed){PressureUsed=true;return true;}
        return false;
    }
    bool CanCredit(unsigned state,bool local,bool visible)const{
        return Active&&At==FinalPhase::Recover&&!Credited&&local&&visible&&state>=FinalEntered&&state<FinalEntered+FinalGoals;
    }
    void CommitCredit(unsigned state){Credited=true;if(FinalWon(state))Active=false;}
};
enum Bit:unsigned{Ready=1,Completed=2};
constexpr bool Has(unsigned s,Bit b){return (s&b)!=0;}
constexpr bool Local(double x,double y,double z){return x>=Start&&B2Drain::Second(x,y,z);}
constexpr unsigned Restore(unsigned s,bool admitted,unsigned works){
    return admitted&&B2Drain::Has(works,B2Drain::Card)&&B2Drain::Has(works,B2Drain::Six)&&!(s&~3u)&&Has(s,Ready)?s:0;
}
// Packed durable extraction: low two bits are confirmed routes; upper bits
// are completed active milliseconds, rounded down. Zero is never a clear.
constexpr unsigned MaxEscapeMs=100000;
constexpr unsigned RestoreClear(unsigned raw,bool campaign,unsigned finalState){
    return campaign&&FinalWon(finalState)&&(raw&3u)!=0&&(raw>>2)<MaxEscapeMs?raw:0u;
}
enum class State {Idle,Running,Expired,Abandoned,Finished};
enum class Pressure{None,Normal,Urgent,Critical};
// A live campaign attempt cannot replace its own safe retry snapshot. The
// extraction owner temporarily proposes a nonzero validated clear before saving.
constexpr bool CheckpointAllowed(State state,bool proposedClear,bool reportVisible){
    return !reportVisible&&(state!=State::Running||proposedClear);
}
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
    unsigned PrepareClear(bool campaign,unsigned finalState,bool local)const{
        if(!campaign||!FinalWon(finalState)||!CanFinish(local)||!std::isfinite(Left)||Left>Budget)return 0;
        const unsigned ms=static_cast<unsigned>((Budget-Left)*1000.);
        return RestoreClear((ms<<2)|(Routes&3u),campaign,finalState);
    }
    // Only the successful owning checkpoint call site may request this.
    bool CommitFinish(){if(!CanFinish(true))return false;At=State::Finished;Paused=false;return true;}
};
}
