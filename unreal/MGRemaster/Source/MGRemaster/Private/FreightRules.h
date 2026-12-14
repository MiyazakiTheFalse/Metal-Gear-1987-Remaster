#pragma once
#include <cmath>
#include "Tideworks.h"

// Standalone industrial encounter. Coordinates in cm, times in seconds.
namespace Freight
{
enum class Station { Dispatch, Return, Bell, Register, Basket, Receipt, Exit, None };
enum class Phase { Waiting, Racing, Holding, Drawn, Released, Complete };
struct Point { int X,Y; const char* Name; };
inline constexpr Point Posts[]={{1350,-820,"DISPATCH"},{1350,820,"RETURN"},
    {380,670,"SHIFT BELL"},{380,-670,"REGISTER"},{2260,-680,"BASKET"},{2260,680,"RECEIPT"},{2460,0,"OUTBOUND"}};
// Separate raw mouse displacement from rate-based analogue movement.
inline double Axis(double Raw)
{
    if(!std::isfinite(Raw)||std::abs(Raw)<=.16)return 0;
    return std::copysign(std::fmin(1.,(std::abs(Raw)-.16)/.84),Raw);
}
inline bool HasManifest(unsigned Schema,unsigned Mission,unsigned Service)
{
    return Schema==2 && Mission==63 && Tideworks::Valid(Service) && (Service&Tideworks::Record);
}
struct Run
{
    Phase Stage=Phase::Waiting;
    double Cab=820, Hold=0;
    bool Bag=false, Copy=false, Read=false, Witness=false, Amnesty=false;
    int Resets=0;
    bool Crew=false;
    int Reports=0;
    bool Caller=false, Recognised=false;
    double Diversion=0, Idle=0;
    void Signal()
    {
        if(!Caller||Open())return;
        if(Recognised){
            Line="Foreman   /   Same call twice? Let me hear the real bell.";
            return;
        }
        if(Stage==Phase::Racing){
            if(Diversion>0){Line="The car is already answering.";return;}
            Recognised=true;Diversion=3.;
            Line="Foreman   /   Hang on. Somebody's still on the lower platform.";
        }else if(Stage==Phase::Holding){
            Recognised=true;
            Use(Station::Bell);
        }else Line="The shift caller is ready. Wait until the cab is moving or blocking Dispatch.";
    }
    const char* Line="Foreman   /   Put the car back. There are still people below.";
    void Arrive(bool Manifest)
    {
        if(!Manifest||Read)return;
        Read=true;
        Line="Quay log   /   Six signatures. The last one matches the name on the cab.";
    }
    bool Open() const { return Stage==Phase::Released || Stage==Phase::Complete; }
    const char* Goal() const
    {
        switch(Stage){
        case Phase::Waiting:return "Claim Dispatch. The moving cab can take it back.";
        case Phase::Racing:return "Reach Return before the cab reaches Dispatch.";

        case Phase::Holding:
            if(Idle<12.)return "Get the foreman off Dispatch.";
            return Caller&&!Recognised ? "Use the shift caller or ring the bell." : "Try the bell by the crew landing.";
        case Phase::Drawn:return Witness ? "Return brings Len down. Dispatch leaves him behind." : "Reclaim Dispatch while he answers the bell.";
        case Phase::Released:
            if(!Bag)return "Collect the wire basket beyond the partition.";
            if(!Copy)return "Take the receipt from the basket clerk's desk.";
            return "Board the outbound car beyond the open partition.";
        default:return Amnesty ? "Shift complete   /   Both crews accounted for." : "Shift complete   /   Freight released.";
        }
    }
    void Use(Station S)
    {
        if(Stage==Phase::Complete)return;
        if(Open()){
            if(S==Station::Basket && !Bag){
                Bag=true;Line="A pair of headphones. One cup is patched with leather.";
            }else if(S==Station::Receipt && Bag){
                Copy=true;Line="Received 09:00. Copy issued 00:11. Somebody heard every word.";
            }else if(S==Station::Exit && Copy){
                Stage=Phase::Complete;
                Line=Amnesty ? "Len   /   Leave the line open. I want to hear them answer." : "A piano plays over the empty channel. One bar, twice.";
            }else Line=Goal();
            return;
        }
        if(S==Station::Register){
            Read=true;
            Line="Register   /   Six names. Five fares paid. The sixth is the foreman's.";
        }else if(S==Station::Dispatch && Stage==Phase::Waiting){
            if(Cab<820){Line="Wait for the cab to return to its starting mark.";return;}
            Stage=Phase::Racing;
            if(Crew && !Resets){
                Diversion=3.;
                Line="Crew   /   We've got the car. Go!";
                return;
            }
            Line=Resets ? "Foreman   /   All right. Show me." : "Foreman   /   I'll have it back before you get across.";
        }else if(S==Station::Return && Stage==Phase::Racing){
            Stage=Phase::Holding;Idle=0;Diversion=0;
            Line="Foreman   /   Fast. Try that again with me sitting on the controls.";
        }else if(S==Station::Bell && (Stage==Phase::Holding||Stage==Phase::Drawn)){
            Witness=Read;Stage=Phase::Drawn;Hold=0;
            Line=Witness ? "Crew   /   Len, we saw the book. You can come home." : "Foreman   /   That's the late shift. Who's still down there?";
        }else if(S==Station::Return && Witness && Stage==Phase::Drawn){
            Stage=Phase::Released;Amnesty=true;
            Line="Foreman   /   Tell them to hold the door. I'm coming down.";
        }else if(S==Station::Dispatch && Stage==Phase::Drawn && Cab>-380){
            Stage=Phase::Released;
            Line="Foreman   /   Clever. Take your car.";
        }else Line=Goal();
    }
    void Step(double Dt)
    {
        if(Dt<=0 || !std::isfinite(Dt))return;
        if(Open()){
            if(Amnesty)Cab=std::fmin(820.,Cab+180*Dt);
            return;
        }
        const double Speed=Resets>=2 ? 105.0 : (Reports>0 && !Resets ? 246. : 212.);
        if(Stage==Phase::Waiting)Cab=std::fmin(820.,Cab+400*Dt);
        if(Stage==Phase::Racing){
            const double Back=std::fmin(Diversion,Dt);
            Diversion-=Back;
            Cab=std::fmin(820.,Cab+Back*240.);
            Cab=std::fmax(-820.,Cab-Speed*(Dt-Back));
            if(Cab<=-820){
                ++Resets;Stage=Phase::Waiting;
                Line="Foreman   /   Back to the start. Watch the overhead rail.";
            }
        }else if(Stage==Phase::Holding){
            Idle+=Dt;
            Cab=std::fmax(-820.,Cab-440*Dt);
        }
        else if(Stage==Phase::Drawn){
            Cab=std::fmin(670.,Cab+360*Dt);
            if(Cab>=670 && !Witness && (Hold+=Dt)>=5){
                Stage=Phase::Holding;Idle=0;Line="Foreman   /   Empty landing. You rang that bell.";
            }
        }
    }
};
}
