#pragma once
#include <cmath>
#include "Tideworks.h"
#include "FreightManifest.h"

// Standalone industrial encounter. Coordinates in cm, times in seconds.
namespace Freight
{
enum class Station { Dispatch, Return, Intercom, Register, Basket, Receipt, Exit, None };
enum class Phase { Waiting, Racing, Holding, Drawn, Released, Complete };
struct Point { int X,Y; const char* Name; };
inline constexpr Point Posts[]={{1350,-820,"DISPATCH"},{1350,820,"RETURN"},
    {380,670,"INTERCOM"},{380,-670,"REGISTER"},{2260,-520,"TAPE (OPTIONAL)"},{2260,380,"RECEIPT 047"},{2460,0,"OUTBOUND"}};
// Separate raw mouse displacement from rate-based analogue movement.
inline double Axis(double Raw)
{
    if(!std::isfinite(Raw)||std::abs(Raw)<=.16)return 0;
    return std::copysign(std::fmin(1.,(std::abs(Raw)-.16)/.84),Raw);
}
inline bool CompletedRescue(unsigned Schema,unsigned Mission,unsigned Service)
{
    return Schema==2 && Mission==63 && Tideworks::Valid(Service) && (Service&Tideworks::Quay);
}
// Persist only confirmed outcomes. Missing or unknown values have no effect.
inline const char* Lead(unsigned Outcome)
{
    switch(Outcome){
    case 1:return "047   /   Scientist's equipment routed to Annex 3. Destination unverified.";
    case 2:return "047   /   Len confirms the scientist's equipment went to Annex 3, east intake.";
    case 3:return "047   /   Len confirms Annex 3, east intake. Control changed the transfer after sealing.";
    default:return "";
    }
}
inline bool HasManifest(unsigned Schema,unsigned Mission,unsigned Service)
{
    return CompletedRescue(Schema,Mission,Service) && (Service&Tideworks::Record);
}
struct Run
{
    Phase Stage=Phase::Waiting;
    double Cab=820, Hold=0;
    bool Bag=false, Copy=false, Read=false, Witness=false, Amnesty=false;
    bool DeskCopy=false, Archive=false;
    bool Log=false, Register=false, Challenged=false, BluffUsed=false, BluffLive=false, BluffWorked=false;
    double Outbound=0;
    double YardTime=0;
    int Resets=0;
    bool Crew=false, HeardDispatch=false;
    bool Vest=false, Relieved=false;
    int Reports=0;
    bool Caller=false, Recognised=false;
    double Diversion=0, Idle=0;
    bool YardOnly=false;
    unsigned Outcome()const{
        return Stage!=Phase::Complete?0:!Amnesty?1:Challenged?3:2;
    }
    // Relief is an invitation to step down, separate from proving who filed 047.
    bool NeedsNumber() const {return (Reports>0 || BluffUsed) && !Register;}
    bool CanRelieve() const {
        return Stage==Phase::Waiting && Vest && HeardDispatch && !NeedsNumber();
    }
    bool OfferRelief(){
        if(!CanRelieve())return false;
        Relieved=Witness=true;
        Stage=Phase::Drawn;
        Hold=Diversion=0;
        Line=Register?"Vale   /   Night ferry. Relief twelve.    Len   /   That's right. Hold Return for me.":
            "Vale   /   Night ferry. I'm your relief.    Len   /   Finally. Hold Return for me.";
        return true;
    }
    bool CanCheckSeal()const{
        return YardOnly && Register && !Log && !Crew && Stage==Phase::Waiting;
    }
    // Two independent documents can establish the contradiction without
    // requiring the player to re-read the register after visiting both sites.
    bool Proof() const {return (DeskCopy && Archive) || (Register && (Log||Crew));}
    double CabSpeed()const{return Resets>=2 ? 105. : (Reports>0 && !Resets ? 246. : 212.);}
    double RaceLeft()const{
        return Diversion+(std::fmin(820.,Cab+240.*Diversion)+820.)/CabSpeed();
    }
    bool Visible(Station S)const{
        if(Stage==Phase::Complete||S==Station::None)return false;
        if(S==Station::Basket)return Open()&&!Bag;
        if(S==Station::Receipt)return Open()&&!Copy;
        if(S==Station::Exit)return Open();
        return !Open();
    }
    bool Actionable(Station S)const{
        if(!Visible(S))return false;
        switch(S){
        case Station::Register:return !Register && !Witness;
        case Station::Intercom:return CanChallenge()||CanBluff()||Stage==Phase::Holding;
        case Station::Dispatch:return (Stage==Phase::Waiting && Cab>=820.)||(Stage==Phase::Drawn && Cab>-380);
        case Station::Return:return CanCheckSeal()||Stage==Phase::Racing||(Stage==Phase::Drawn&&Witness);
        case Station::Exit:return Copy;
        default:return true;
        }
    }
    bool CanChallenge() const {
        return Proof() && !Witness && Stage!=Phase::Racing && !Open();
    }
    bool CanBluff() const {return (Register||HeardDispatch) && !BluffUsed && Stage==Phase::Waiting;}
    void Bluff(){
        if(!CanBluff())return;
        BluffUsed=BluffLive=true;
        Stage=Phase::Drawn;Hold=Diversion=0;
        Line="Vale   /   Dispatch here. Collect passenger 047 at Return.    Len   /   On my way.";
    }
    double Window()const{
        return std::fmax(0.,(BluffLive?10.:5.)-Hold);
    }
    const char* File()const{
        if(Copy&&!Bag)return "047    Scientist's equipment sent to Annex 3. Listen to the tape or board now.";
        if(Bag)return "047    Rescue tape   09:00 recorded / 00:11 issued    Sender   Control";
        if(Relieved)return "047    Len accepted the handover. His shift ends here.";
        if(Challenged)return "047    Len confirms Control added VALE after the car was sealed.";
        if(Witness||Open())return "047    VALE filed 13 Nov 23:40. Rescue briefing 14 Nov 03:10.";
        if(CanRelieve())return "Night ferry   /   Offer relief at Return. To expose the forgery, use evidence at Intercom.";
        if(Stage==Phase::Waiting && Vest && HeardDispatch && NeedsNumber())
            return "Len wants a shift number. Read the register, then offer relief at Return.";
        if(DeskCopy&&Archive)return "047    Seal 22:50 / amendment 23:40. Show both copies at Intercom.";
        if(Proof())return Log?"047    Sealed EMPTY. Register lists VALE. Confront Len at Intercom.":
            "047    Crew signed out an empty car. Register lists VALE. Confront Len at Intercom.";
        if(HeardDispatch && CanBluff())return "047    Dispatch calls Len to Return. Repeat the call at Intercom to bluff.";
        if(CanCheckSeal())return "047    Return keeps a duplicate seal. Compare it with the register.";
        if(Register&&BluffUsed)return "047    Dispatch exposed the bluff. Get the quay log or race from Dispatch.";
        if(Register)return "047    VALE filed 13 Nov 23:40. Find the quay log or bluff at Intercom.";
        if(Log||Crew)return "047    Empty car at sign-off. Check the yard register for a passenger.";
        return "047    VALE filed 13 Nov 23:40. Rescue briefing 14 Nov 03:10.";
    }
    const char* Radio()const{
        if(Outbound<3.6&&!Bag)return "Vale   /   I have the receipt. Why did the scientist's gear travel on my ticket?";
        if(Outbound<3.6)return "Vale   /   Nine minutes on the original. You sent me eleven seconds.";
        if(Outbound<7.)return "Control   /   Destroy the receipt. Is the foreman with you?";
        if(Relieved && Amnesty)return "Len   /   Annex 3, east intake. That's where I took the gear. Thanks for taking my shift.";
        if(Amnesty)return Challenged?"Len   /   Annex 3. East intake. That's where Control changed the paperwork.":"Len   /   I took the scientist's gear to Annex 3. East intake.";
        if(Relieved)return "Len   /   You said you were my relief. Why is the car leaving without me?";
        if(Challenged)return "Vale   /   I left him. He told me who changed the manifest.";
        return BluffWorked?"Vale   /   He fell for the call. I kept the receipt.":"Vale   /   He's still up there. Who filed my transfer?";
    }
    void Signal()
    {
        if(!Caller||Open()||Stage==Phase::Drawn)return;
        if(Recognised){
            Line="Foreman   /   Same call twice? Try the intercom.";
            return;
        }
        if(Stage==Phase::Racing){
            if(Diversion>0){Line="The car is already answering.";return;}
            Recognised=true;Diversion=3.;
            Line="Foreman   /   Hang on. Somebody's still on the lower platform.";
        }else if(Stage==Phase::Holding){
            Recognised=true;
            Use(Station::Intercom,true);
        }else Line="The shift caller is ready. Wait until the cab is moving or blocking Dispatch.";
    }
    const char* Line="Len   /   Your name was on transfer 047 before you took the job.";
    void Arrive(bool Manifest,bool Seal=false)
    {
        if(Open()||((!Manifest||Archive)&&(!Seal||DeskCopy)))return;
        Archive|=Manifest;DeskCopy|=Seal;
        Log=Read=true;
        Line=DeskCopy&&Archive?"Vale   /   The seal predates my booking. I'll put both copies to Len.":
            DeskCopy?"Seal 047   /   Signed EMPTY at 22:50. Compare it with the register.":
            "Quay log   /   Transfer amended at 23:40. Compare the register.";
    }
    bool Open() const { return Stage==Phase::Released || Stage==Phase::Complete; }
    const char* Goal() const
    {
        switch(Stage){
        case Phase::Waiting:
            if(CanRelieve())return Proof()?"Offer relief at Return or confront Len at Intercom.":
                CanBluff()?"Offer relief at Return, bluff at Intercom or race from Dispatch.":
                "Offer relief at Return or race from Dispatch.";
            if(Vest && HeardDispatch && NeedsNumber())return Proof()?"Intercom for proof, or read the register for your relief number.":
                "Len wants a shift number. Read the register for relief or race from Dispatch.";
            if(Proof())return "Challenge Len at Intercom or start the race at Dispatch.";
            if(HeardDispatch && CanBluff())return "Repeat the call at Intercom to bluff, or investigate the register.";
            if(Crew && !Register && !Log)return "Crew can back the register or hold the cab for three seconds on the first race.";
            if(CanCheckSeal())return BluffUsed?"Check the seal at Return or race from Dispatch.":"Check the seal at Return, bluff at Intercom or race from Dispatch.";
            if(Register&&!BluffUsed)return "Bluff at Intercom, verify the transfer at the quay or race from Dispatch.";
            if(Register)return "Find the quay log or start the race at Dispatch.";
            return YardTime>12.?"Read the register on the left or start the race at Dispatch.":"Check the register or race from Dispatch to Return.";
        case Phase::Racing:return "Reach Return before the cab reaches Dispatch.";

        case Phase::Holding:
            if(CanChallenge())return "Confront Len at Intercom.";
            if(Idle<12.)return "Draw Len away from Dispatch. Try the intercom.";
            return Caller&&!Recognised ? "Use the shift caller or the intercom." : "Use the intercom beside the crew landing.";
        case Phase::Drawn:
            if(!Witness && CanChallenge())return "Use Dispatch to leave or show the records at Intercom.";
            return Witness ? "Return brings Len down. Dispatch leaves him behind." : "Use Dispatch while Len checks the landing.";
        case Phase::Released:
            if(!Copy)return "Take receipt 047 beside Outbound. The recording is optional.";
            if(!Bag)return "Board now or listen to the original recording first.";
            return "Board the outbound car beyond the open partition.";
        default:return Amnesty ? "Shift complete   /   Both crews accounted for." : "Shift complete   /   Freight released.";
        }
    }
    void Use(Station S,bool ByCaller=false)
    {
        if(Stage==Phase::Complete)return;
        if(Open()){
            if(S==Station::Basket && !Bag){
                Bag=true;Line="Tape   /   Nine minutes recorded. Eleven seconds issued. The cut section names Vale.";
            }else if(S==Station::Receipt && !Copy){
                Copy=true;Line="Receipt 047   /   Scientist's equipment forwarded to Annex 3. Control kept the original tape.";
            }else if(S==Station::Exit && Copy){
                Stage=Phase::Complete;
                Outbound=0;
                Line=Radio();
            }else Line=Goal();
            return;
        }
        if(S==Station::Return && CanCheckSeal()){
            Log=Read=true;
            Line="Seal 047   /   Empty at 22:50. Signed by Len. His register lists a passenger.";
        }else if(S==Station::Register){
            Register=Read=true;
            Line=CanRelieve()?"Register   /   Relief 12. Vale. Use the phrase at Return.":
                Proof()?"Vale   /   They put me on an empty car. Len needs to see this.":
                "Register   /   Transfer 047. Passenger Vale. Filed yesterday at 23:40.";
        }else if(S==Station::Intercom && !ByCaller && CanChallenge()){
            Witness=Challenged=true;BluffLive=false;Stage=Phase::Drawn;Hold=Diversion=0;
            Line=Log?"Len   /   That's my seal. Control added your name after I locked the car.":
                "Len   /   Five people saw me seal it empty. Control added your name.";
        }else if(S==Station::Intercom && Stage==Phase::Waiting){
            Line=CanBluff()?"Vale   /   I can pose as Dispatch. He'll only fall for it once.":"Find the register or start the race at Dispatch.";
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
        }else if(S==Station::Intercom && Stage==Phase::Holding){
            Witness=Read;Stage=Phase::Drawn;Hold=0;
            Line=Witness ? "Len   /   You have the paperwork? Hold the car. I'll testify." : "Len   /   Who called from the lower platform?";
        }else if(S==Station::Return && Witness && Stage==Phase::Drawn){
            Stage=Phase::Released;Amnesty=true;
            Line="Foreman   /   Tell them to hold the door. I'm coming down.";
        }else if(S==Station::Dispatch && Stage==Phase::Drawn && Cab>-380){
            Stage=Phase::Released;BluffWorked=BluffLive;BluffLive=false;
            Line="Len   /   So that's what you wanted. Take the car.";
        }else Line=Goal();
    }
    void Step(double Dt)
    {
        if(Dt<=0 || !std::isfinite(Dt))return;
        YardTime+=Dt;
        if(Stage==Phase::Complete){Outbound+=Dt;Line=Radio();}
        if(Open()){
            if(Amnesty)Cab=std::fmin(820.,Cab+180*Dt);
            return;
        }
        const double Speed=CabSpeed();
        if(Stage==Phase::Waiting)Cab=std::fmin(820.,Cab+400*Dt);
        if(Stage==Phase::Racing){
            const double Back=std::fmin(Diversion,Dt);
            Diversion-=Back;
            Cab=std::fmin(820.,Cab+Back*240.);
            Cab=std::fmax(-820.,Cab-Speed*(Dt-Back));
            if(Cab<=-820){
                ++Resets;Stage=Phase::Waiting;
                Line=Resets>=2?"Len   /   I'll run it at half speed. Try Dispatch again.":"Len   /   Back to Dispatch. Reach Return before I cross.";
            }
        }else if(Stage==Phase::Holding){
            Idle+=Dt;
            Cab=std::fmax(-820.,Cab-440*Dt);
        }
        else if(Stage==Phase::Drawn){
            const double Transit=std::fmax(0.,(670.-Cab)/360.);
            if(Cab<670.)Cab=std::fmin(670.,Cab+360*Dt);
            else Cab=std::fmax(670.,Cab-360*Dt);
            if(!Witness)Hold+=BluffLive?Dt:std::fmax(0.,Dt-Transit);
            if(!Witness && Window()<=0){
                if(BluffLive){
                    BluffLive=false;Stage=Phase::Waiting;
                    Line="Len   /   Dispatch just called back. Nice try.    Check the records or race.";
                }else{
                    Stage=Phase::Holding;Idle=0;Line="Len   /   Empty landing. Who called me down here?";
                }
                Hold=0;
            }
        }
    }
};
}
